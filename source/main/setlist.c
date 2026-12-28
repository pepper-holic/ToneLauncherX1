#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "control.h"
#include "setlist.h"

#define NVS_NAMESPACE       "storage"
#define NVS_KEY_SETLIST     "setlist"

typedef struct
{
    uint8_t count;
    uint8_t presets[SETLIST_MAX];
} tSetlist;

static const char* TAG = "app_setlist";

static portMUX_TYPE Mux = portMUX_INITIALIZER_UNLOCKED;
static tSetlist List;               // the display changes it, the control task goes through it
static int Position = -1;
static bool IsStarted = false;

static bool is_valid(const uint8_t* presets, uint8_t count)
{
    if (count > SETLIST_MAX)
    {
        return false;
    }
    for (uint8_t index = 0; index < count; index++)
    {
        if (presets[index] >= MAX_SUPPORTED_PRESETS)
        {
            return false;
        }
    }
    return true;
}

void setlist_load(void)
{
    nvs_handle_t handle;
    tSetlist loaded = {0};
    size_t length = sizeof(loaded);

    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    {
        return;
    }

    esp_err_t err = nvs_get_blob(handle, NVS_KEY_SETLIST, (void*)&loaded, &length);
    nvs_close(handle);

    if (err == ESP_ERR_NVS_NOT_FOUND)
    {
        return;
    }
    if ((err != ESP_OK) || (length != sizeof(loaded)) || !setlist_replace(loaded.presets, loaded.count))
    {
        ESP_LOGE(TAG, "Load failed: %s", esp_err_to_name(err));
    }
}

esp_err_t setlist_save(void)
{
    nvs_handle_t handle;
    tSetlist copy;

    portENTER_CRITICAL(&Mux);
    copy = List;
    portEXIT_CRITICAL(&Mux);

    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY_SETLIST, (void*)&copy, sizeof(copy));
        if (err == ESP_OK)
        {
            err = nvs_commit(handle);
        }
        nvs_close(handle);
    }

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Save failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t setlist_clear(void)
{
    setlist_replace(NULL, 0);
    return setlist_save();
}

uint8_t setlist_get_count(void)
{
    return List.count;
}

uint8_t setlist_get(uint8_t index)
{
    return (index < SETLIST_MAX) ? List.presets[index] : 0;
}

bool setlist_replace(const uint8_t* presets, uint8_t count)
{
    if (!is_valid(presets, count))
    {
        return false;
    }

    portENTER_CRITICAL(&Mux);
    memset((void*)&List, 0, sizeof(List));
    if (count > 0)
    {
        memcpy((void*)List.presets, (void*)presets, count);
    }
    List.count = count;
    Position = -1;
    IsStarted = false;
    portEXIT_CRITICAL(&Mux);
    return true;
}

bool setlist_add(uint8_t preset)
{
    bool is_added = false;

    portENTER_CRITICAL(&Mux);
    if ((List.count < SETLIST_MAX) && (preset < MAX_SUPPORTED_PRESETS))
    {
        List.presets[List.count++] = preset;
        is_added = true;
    }
    portEXIT_CRITICAL(&Mux);
    return is_added;
}

void setlist_remove(uint8_t index)
{
    portENTER_CRITICAL(&Mux);
    if (index < List.count)
    {
        List.count--;
        memmove((void*)&List.presets[index], (void*)&List.presets[index + 1], List.count - index);

        // also if it is the current one: the one that takes its place comes next
        Position -= (index <= Position) ? 1 : 0;
        IsStarted = IsStarted && (List.count > 0);
    }
    portEXIT_CRITICAL(&Mux);
}

void setlist_swap_with_next(uint8_t index)
{
    portENTER_CRITICAL(&Mux);
    if (index + 1 < List.count)
    {
        uint8_t preset = List.presets[index];
        List.presets[index] = List.presets[index + 1];
        List.presets[index + 1] = preset;

        if (Position == index)
        {
            Position++;
        }
        else if (Position == index + 1)
        {
            Position--;
        }
    }
    portEXIT_CRITICAL(&Mux);
}

bool setlist_start(uint8_t current_preset, uint8_t* preset)
{
    portENTER_CRITICAL(&Mux);
    IsStarted = List.count > 0;
    if (IsStarted && ((Position < 0) || (Position >= List.count) || (List.presets[Position] != current_preset)))
    {
        Position = 0;
        for (int index = 0; index < List.count; index++)
        {
            if (List.presets[index] == current_preset)
            {
                Position = index;
                break;
            }
        }
    }
    *preset = IsStarted ? List.presets[Position] : current_preset;
    bool is_started = IsStarted;
    portEXIT_CRITICAL(&Mux);
    return is_started;
}

void setlist_stop(void)
{
    IsStarted = false;
}

bool setlist_is_started(void)
{
    return IsStarted;
}

int setlist_get_position(void)
{
    return Position;
}

// -1 at the end
static int find_neighbour(bool is_forward, bool is_loop)
{
    int next = is_forward ? (Position + 1) : (Position - 1);

    if ((next >= 0) && (next < List.count))
    {
        return next;
    }
    if (!is_loop || (List.count == 0))
    {
        return -1;
    }
    return is_forward ? 0 : (List.count - 1);
}

static bool find_preset(bool is_forward, bool is_loop, bool is_moving, uint8_t* preset)
{
    portENTER_CRITICAL(&Mux);
    int next = find_neighbour(is_forward, is_loop);
    if (next >= 0)
    {
        *preset = List.presets[next];
        Position = is_moving ? next : Position;
    }
    portEXIT_CRITICAL(&Mux);
    return next >= 0;
}

bool setlist_step(bool is_forward, bool is_loop, uint8_t* preset)
{
    return find_preset(is_forward, is_loop, true, preset);
}

bool setlist_peek_next(bool is_loop, uint8_t* preset)
{
    return find_preset(true, is_loop, false, preset);
}
