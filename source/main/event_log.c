#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "control.h"
#include "event_log.h"

#define PARTITION           "scenes"
#define NVS_NAMESPACE       "eventlog"
#define NVS_KEY             "log"
#define FORMAT_VERSION      2
#define OLD_FORMAT_VERSION  1
#define OLD_SIZE            40
#define MICROSECONDS        1000000

typedef struct
{
    uint32_t version;
    uint16_t start;
    uint16_t next;
    tLogEntry entries[EVENT_LOG_SIZE];      // ring
} tLog;

// what was saved up to version 0.1.3
typedef struct
{
    uint32_t version;
    uint16_t start;
    uint16_t next;
    tLogEntry entries[OLD_SIZE];
} tOldLog;

static const char* TAG = "app_event_log";
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static tLog Log;

// The short log is at the start of the long one. Its copy behind it is put in order, without needing the stack
static void convert_old_log(void)
{
    uint16_t oldest = Log.next;

    memcpy((void*)&Log.entries[OLD_SIZE], (void*)Log.entries, OLD_SIZE * sizeof(tLogEntry));
    for (uint16_t index = 0; index < OLD_SIZE; index++)
    {
        Log.entries[index] = Log.entries[OLD_SIZE + (oldest + index) % OLD_SIZE];
    }
    memset((void*)&Log.entries[OLD_SIZE], 0, (EVENT_LOG_SIZE - OLD_SIZE) * sizeof(tLogEntry));
    Log.version = FORMAT_VERSION;
    Log.next = OLD_SIZE;
}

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
    if ((err == ESP_OK) && (length == sizeof(tOldLog)) && (Log.version == OLD_FORMAT_VERSION) && (Log.next < OLD_SIZE))
    {
        convert_old_log();
    }
    else if ((err != ESP_OK) || (length != sizeof(Log)) || (Log.version != FORMAT_VERSION) || (Log.next >= EVENT_LOG_SIZE))
    {
        memset((void*)&Log, 0, sizeof(Log));
        Log.version = FORMAT_VERSION;
    }
    Log.start++;
}

void event_log_add(tLogType type, uint8_t value)
{
    event_log_add_detail(type, value, 0);
}

void event_log_add_detail(tLogType type, uint8_t value, uint16_t detail)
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
        last->detail = detail;
        count = last->count;
    }
    else
    {
        Log.entries[Log.next] = (tLogEntry){.seconds = seconds, .start = Log.start, .count = 1, .type = (uint8_t)type, .value = value, .detail = detail};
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
    nvs_handle_t handle;
    tLog* copy = heap_caps_malloc(sizeof(tLog), MALLOC_CAP_SPIRAM);

    if (copy == NULL)
    {
        ESP_LOGE(TAG, "Save failed: no memory");
        return ESP_ERR_NO_MEM;
    }

    portENTER_CRITICAL(&lock);
    *copy = Log;
    portEXIT_CRITICAL(&lock);

    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY, (void*)copy, sizeof(tLog));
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
    heap_caps_free(copy);
    return err;
}
