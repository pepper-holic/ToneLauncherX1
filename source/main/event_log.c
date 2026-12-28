#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "control.h"
#include "event_log.h"

#define PARTITION           "scenes"
#define NVS_NAMESPACE       "eventlog"
#define NVS_KEY             "log"
#define FORMAT_VERSION      1
#define MICROSECONDS        1000000

typedef struct
{
    uint32_t version;
    uint16_t start;
    uint16_t next;
    tLogEntry entries[EVENT_LOG_SIZE];      // ring
} tLog;

static const char* TAG = "app_event_log";
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static tLog Log;

void event_log_load(void)
{
    nvs_handle_t handle;
    size_t length = sizeof(Log);
    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READONLY, &handle);

    if (err == ESP_OK)
    {
        err = nvs_get_blob(handle, NVS_KEY, (void*)&Log, &length);
        nvs_close(handle);
    }
    if ((err != ESP_OK) || (length != sizeof(Log)) || (Log.version != FORMAT_VERSION) || (Log.next >= EVENT_LOG_SIZE))
    {
        memset((void*)&Log, 0, sizeof(Log));
        Log.version = FORMAT_VERSION;
    }
    Log.start++;
}

void event_log_add(tLogType type, uint8_t value)
{
    uint32_t seconds = (uint32_t)(esp_timer_get_time() / MICROSECONDS);
    uint16_t count = 1;

    ESP_LOGW(TAG, "Event %d, value %d", (int)type, (int)value);

    portENTER_CRITICAL(&lock);
    tLogEntry* last = &Log.entries[(Log.next + EVENT_LOG_SIZE - 1) % EVENT_LOG_SIZE];
    if ((last->type == type) && (last->value == value) && (last->start == Log.start))
    {
        last->count += last->count < UINT16_MAX;
        last->seconds = seconds;
        count = last->count;
    }
    else
    {
        Log.entries[Log.next] = (tLogEntry){.seconds = seconds, .start = Log.start, .count = 1, .type = (uint8_t)type, .value = value};
        Log.next = (Log.next + 1) % EVENT_LOG_SIZE;
    }
    portEXIT_CRITICAL(&lock);

    // something that keeps failing would write to the flash all the time, so only for 1, 2, 4, 8...
    if ((count & (count - 1)) == 0)
    {
        control_request_save_event_log();
    }
}

uint16_t event_log_get_all(tLogEntry* entries)
{
    uint16_t count = 0;

    portENTER_CRITICAL(&lock);
    for (uint16_t age = 1; age <= EVENT_LOG_SIZE; age++)
    {
        const tLogEntry* entry = &Log.entries[(Log.next + EVENT_LOG_SIZE - age) % EVENT_LOG_SIZE];
        if (entry->type != LOG_NONE)
        {
            entries[count++] = *entry;
        }
    }
    portEXIT_CRITICAL(&lock);
    return count;
}

uint16_t event_log_get_start(void)
{
    return Log.start;
}

esp_err_t event_log_save(void)
{
    static tLog copy;
    nvs_handle_t handle;

    portENTER_CRITICAL(&lock);
    copy = Log;
    portEXIT_CRITICAL(&lock);

    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY, (void*)&copy, sizeof(copy));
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
