#include <math.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "control.h"
#include "event_log.h"
#include "tonex_params.h"
#include "usb_comms.h"
#include "solo_boost.h"

#define PARTITION           "scenes"
#define NVS_NAMESPACE       "boost"
#define NVS_KEY             "state"
#define SMALLEST_BOOST      0.5f
#define SAME_VOLUME         0.3f            // the pedal rounds the volume
#define QUIET_TIME_MS       2000            // so that turning the knob is one write to the flash

static const int Amounts[] = {3, 6, 9};

static uint8_t amount_index = 0;
static bool is_boosted = false;
static bool is_unverified = false;          // the volume of the pedal isn't known yet
static float normal_volume;
static float boosted_volume;
static bool is_unsaved = false;
static bool is_sending = false;             // the pedal hasn't confirmed the last switching
static bool was_boosted;                    // before it
static float volume_before;
static float sent_volume;
static uint32_t change_time;

typedef struct
{
    float normal_volume;
    float boosted_volume;
    uint32_t is_boosted;
} tSavedBoost;

static const char* TAG = "app_boost";

void solo_boost_load(void)
{
    nvs_handle_t handle;
    tSavedBoost saved = {0};
    size_t length = sizeof(saved);

    if (nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    {
        // nothing was saved yet
        return;
    }
    if ((nvs_get_blob(handle, NVS_KEY, (void*)&saved, &length) == ESP_OK) && (length == sizeof(saved)) && (saved.is_boosted == 1))
    {
        normal_volume = saved.normal_volume;
        boosted_volume = saved.boosted_volume;
        is_boosted = true;
        is_unverified = true;
    }
    nvs_close(handle);
}

esp_err_t solo_boost_save(void)
{
    nvs_handle_t handle;
    tSavedBoost saved = {.normal_volume = normal_volume, .boosted_volume = boosted_volume, .is_boosted = is_boosted};
    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY, (void*)&saved, sizeof(saved));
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

void solo_boost_pedal_connected(void)
{
    is_unverified = is_boosted;
    is_sending = false;
}

void solo_boost_send_failed(void)
{
    if (!is_sending)
    {
        return;
    }
    is_sending = false;
    if (is_boosted != was_boosted)
    {
        is_boosted = was_boosted;
        control_request_save_boost();
    }
}

void solo_boost_volume_received(float volume)
{
    is_sending = false;
    if (!is_unverified)
    {
        return;
    }
    is_unverified = false;
    if (fabsf(volume - boosted_volume) < SAME_VOLUME)
    {
        event_log_add(LOG_BOOST_LEFT_ON, 0);
    }
    else
    {
        is_boosted = false;
        control_request_save_boost();
    }
}

static bool get_volume(float* volume, float* min, float* max)
{
    tModellerParameter* params;

    if (tonex_params_get_locked_access(&params) != ESP_OK)
    {
        return false;
    }
    *volume = params[TONEX_GLOBAL_MASTER_VOLUME].Value;
    *min = params[TONEX_GLOBAL_MASTER_VOLUME].Min;
    *max = params[TONEX_GLOBAL_MASTER_VOLUME].Max;
    tonex_params_release_locked_access();
    return true;
}

// the volume can be turned while it is on. Both volumes follow, so that the pedal is recognized after a loss of power
void solo_boost_track(uint32_t time_ms)
{
    float volume;
    float min;
    float max;

    if (is_boosted && !is_unverified && get_volume(&volume, &min, &max))
    {
        // the old volume means that the pedal hasn't confirmed the boost yet
        if ((fabsf(volume - boosted_volume) >= SAME_VOLUME) && (fabsf(volume - normal_volume) >= SAME_VOLUME))
        {
            normal_volume += volume - boosted_volume;
            boosted_volume = volume;
            is_unsaved = true;
            change_time = time_ms;
        }
        if (is_unsaved && (time_ms - change_time >= QUIET_TIME_MS))
        {
            is_unsaved = false;
            control_request_save_boost();
        }
    }
}

bool solo_boost_is_on(void)
{
    return is_boosted;
}

int solo_boost_get_amount(void)
{
    return Amounts[amount_index];
}

void solo_boost_next_amount(void)
{
    if (!is_boosted)
    {
        amount_index = (amount_index + 1) % (sizeof(Amounts) / sizeof(Amounts[0]));
    }
}

static void send_volume(bool is_on, float volume, float target)
{
    // before it is sent, as it can fail at once
    if (!is_sending)
    {
        was_boosted = is_boosted;
        volume_before = volume;
    }
    is_sending = true;
    sent_volume = target;
    is_boosted = is_on;
    is_unverified = false;
    is_unsaved = false;
    usb_modify_parameter(TONEX_GLOBAL_MASTER_VOLUME, target);
    control_request_save_boost();
}

bool solo_boost_set(bool is_on)
{
    float volume;
    float min;
    float max;

    if (is_on == is_boosted)
    {
        return true;
    }
    if (!get_volume(&volume, &min, &max))
    {
        return false;
    }

    if (is_on)
    {
        // switched off just before: the volume here is still the louder one
        float base = (is_sending && (volume == volume_before)) ? sent_volume : volume;
        float target = fminf(base + Amounts[amount_index], max);
        if (target - base < SMALLEST_BOOST)
        {
            return false;
        }
        normal_volume = base;
        boosted_volume = target;
        send_volume(true, volume, target);
    }
    else
    {
        // keep a change that was made meanwhile. The old volume means that the pedal hasn't confirmed the boost yet
        bool is_untouched = is_unverified || (fabsf(volume - boosted_volume) < SAME_VOLUME) || (fabsf(volume - normal_volume) < SAME_VOLUME);
        float target = is_untouched ? normal_volume : volume - (boosted_volume - normal_volume);
        send_volume(false, volume, fmaxf(target, min));
    }
    return true;
}
