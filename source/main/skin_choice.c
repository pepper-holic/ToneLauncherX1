#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "control.h"
#include "skin_choice.h"
#include "skin_match.h"
#include "skin_merge.h"

#define PARTITION       "scenes"
#define NVS_NAMESPACE   "skinnames"
#define NVS_KEY         "chosen"
#define MAX_CHOICES     40          // twice the presets of the pedal, then the oldest is forgotten

typedef struct
{
    char name[MAX_PRESET_NAME_LENGTH];
    uint8_t skin;
} tChoice;

static const char* TAG = "app_skin_choice";

static tChoice Choices[MAX_CHOICES];        // the newest is the first, an empty name is the end

static int find_name(const char* name)
{
    for (int index = 0; (index < MAX_CHOICES) && (Choices[index].name[0] != 0); index++)
    {
        if (strcmp(Choices[index].name, name) == 0)
        {
            return index;
        }
    }
    return -1;
}

void skin_choice_load(void)
{
    nvs_handle_t handle;
    size_t length = sizeof(Choices);

    memset((void*)Choices, 0, sizeof(Choices));
    if (nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    {
        // nothing was saved yet
        return;
    }
    if ((nvs_get_blob(handle, NVS_KEY, (void*)Choices, &length) != ESP_OK) || (length != sizeof(Choices)))
    {
        memset((void*)Choices, 0, sizeof(Choices));
    }
    nvs_close(handle);
    for (int index = 0; index < MAX_CHOICES; index++)
    {
        Choices[index].name[MAX_PRESET_NAME_LENGTH - 1] = 0;
    }
}

uint8_t skin_choice_get(const char* name)
{
    int index = find_name(name);

    return ((index >= 0) && (Choices[index].skin < SKIN_MAX)) ? skin_get_merged(Choices[index].skin) : skin_match_name(name);
}

void skin_choice_set(const char* name, uint8_t skin)
{
    int index = find_name(name);

    if (index >= 0)
    {
        memmove((void*)&Choices[index], (void*)&Choices[index + 1], (MAX_CHOICES - 1 - index) * sizeof(tChoice));
        memset((void*)&Choices[MAX_CHOICES - 1], 0, sizeof(tChoice));
    }
    if ((skin < SKIN_MAX) && (name[0] != 0))
    {
        memmove((void*)&Choices[1], (void*)&Choices[0], (MAX_CHOICES - 1) * sizeof(tChoice));
        snprintf(Choices[0].name, sizeof(Choices[0].name), "%s", name);
        Choices[0].skin = skin;
    }
}

esp_err_t skin_choice_save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY, (void*)Choices, sizeof(Choices));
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

esp_err_t skin_choice_clear(void)
{
    memset((void*)Choices, 0, sizeof(Choices));
    return skin_choice_save();
}
