#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "esp_attr.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "event_log.h"
#include "crash_record.h"

#define PARTITION       "scenes"
#define NVS_NAMESPACE   "eventlog"
#define NVS_KEY         "crash"
#define STATE_READY     0x52454459      // random numbers after the power was off
#define STATE_CRASHED   0x43525348

typedef struct
{
    tCrash crash;
    uint32_t start;
} tSavedCrash;

static const char* TAG = "app_crash_record";
static tSavedCrash Saved;

RTC_NOINIT_ATTR tCrash crash_caught;

// in the internal RAM, as the flash may not be readable after a crash
static uint32_t IRAM_ATTR get_checksum(const tCrash* crash)
{
    const uint32_t* words = (const uint32_t*)crash;
    uint32_t sum = 0;

    for (uint32_t index = 0; index < offsetof(tCrash, checksum) / sizeof(uint32_t); index++)
    {
        sum = ((sum << 5) | (sum >> 27)) ^ words[index];
    }
    return sum;
}

bool IRAM_ATTR crash_record_is_ready(void)
{
    return crash_caught.state == STATE_READY;
}

void IRAM_ATTR crash_record_close(void)
{
    crash_caught.state = STATE_CRASHED;
    crash_caught.checksum = get_checksum(&crash_caught);
}

static esp_err_t save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY, (void*)&Saved, sizeof(Saved));
        if (err == ESP_OK)
        {
            err = nvs_commit(handle);
        }
        nvs_close(handle);
    }
    return err;
}

static void read_saved(void)
{
    nvs_handle_t handle;
    size_t length = sizeof(Saved);
    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READONLY, &handle);

    if (err == ESP_OK)
    {
        err = nvs_get_blob(handle, NVS_KEY, (void*)&Saved, &length);
        nvs_close(handle);
    }
    if ((err != ESP_OK) || (length != sizeof(Saved)) || (Saved.crash.checksum != get_checksum(&Saved.crash)))
    {
        memset((void*)&Saved, 0, sizeof(Saved));
    }
}

void crash_record_load(const char* build)
{
    if ((crash_caught.state == STATE_CRASHED) && (crash_caught.checksum == get_checksum(&crash_caught)))
    {
        Saved.crash = crash_caught;
        Saved.start = (uint16_t)(event_log_get_start() - 1);

        esp_err_t err = save();
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Save failed: %s", esp_err_to_name(err));
        }
    }
    else
    {
        read_saved();
    }

    memset((void*)&crash_caught, 0, sizeof(crash_caught));
    snprintf(crash_caught.build, sizeof(crash_caught.build), "%s", build);
    crash_caught.state = STATE_READY;
}

bool crash_record_get_text(char* text, uint16_t length)
{
    const tCrash* crash = &Saved.crash;

    if (crash->state != STATE_CRASHED)
    {
        return false;
    }

    int used = snprintf(text, length, "%.*s | %.*s | %.*s | %u s |", (int)sizeof(crash->build), crash->build, (int)sizeof(crash->task), crash->task,
        (int)sizeof(crash->reason), crash->reason, (unsigned)crash->seconds);
    for (uint8_t index = 0; (index < CRASH_DEPTH) && (crash->addresses[index] != 0) && (used < length); index++)
    {
        used += snprintf(&text[used], length - used, " 0x%08x", (unsigned)crash->addresses[index]);
    }
    return true;
}

uint16_t crash_record_get_start(void)
{
    return (uint16_t)Saved.start;
}
