#include "freertos/FreeRTOS.h"
#include "esp_err.h"
#include "esp_log.h"
#include "control.h"
#include "tonex_params.h"
#include "tone_backup.h"
#include "tone_memory.h"
#include "tone_origin.h"
#include "tone_scenes.h"
#include "tone_snapshot.h"

#define NO_PRESET   0xFFFF

static const char* TAG = "app_tone_snapshot";

static float SavedValues[TONEX_PARAM_LAST];
static float SceneValues[TONEX_PARAM_LAST];
static const float* TargetValues = SavedValues;     // that are being sent
static bool IsScene = false;
static uint16_t SavedPreset = NO_PRESET;
static uint16_t NextIndex = TONEX_PARAM_LAST;
static uint16_t EndIndex = TONEX_PARAM_LAST;
static uint16_t WaitingPreset = NO_PRESET;          // a scene that was chosen before its preset was read
static uint8_t WaitingScene;

static bool start_sending(const float* values, bool is_scene, uint16_t first, uint16_t end)
{
    TargetValues = values;
    IsScene = is_scene;
    NextIndex = first;
    EndIndex = end;
    return true;
}

void tone_snapshot_reset(void)
{
    SavedPreset = NO_PRESET;
    NextIndex = TONEX_PARAM_LAST;
}

static void start_waiting_scene(uint16_t preset)
{
    if (WaitingPreset == preset)
    {
        tone_snapshot_start_scene(preset, WaitingScene, preset);
    }
    WaitingPreset = NO_PRESET;
}

void tone_snapshot_preset_loaded(uint16_t preset)
{
    tModellerParameter* param_ptr;

    if (preset == SavedPreset)
    {
        // same preset sent again, maybe after edits. Keep the original values
        return;
    }

    tone_snapshot_reset();

    if (tonex_params_get_locked_access(&param_ptr) == ESP_OK)
    {
        for (uint16_t index = 0; index < TONEX_PARAM_LAST; index++)
        {
            SavedValues[index] = param_ptr[index].Value;
        }
        tonex_params_release_locked_access();

        SavedPreset = preset;
        ESP_LOGI(TAG, "Saved tone of preset %d", (int)preset);
        start_waiting_scene(preset);
    }
}

void tone_snapshot_preset_changing(uint16_t new_preset)
{
    NextIndex = TONEX_PARAM_LAST;

    if (new_preset != SavedPreset)
    {
        // never send the old values to the new preset
        tone_snapshot_reset();
        WaitingPreset = NO_PRESET;
    }
}

bool tone_snapshot_start_restore(uint16_t active_preset)
{
    if ((SavedPreset == NO_PRESET) || (SavedPreset != active_preset))
    {
        ESP_LOGW(TAG, "No saved tone for preset %d", (int)active_preset);
        return false;
    }

    tone_scenes_forget_use(active_preset);
    return start_sending(SavedValues, false, 0, TONEX_PARAM_LAST);
}

bool tone_snapshot_start_scene(uint16_t preset, uint8_t scene, uint16_t active_preset)
{
    if ((preset != active_preset) || !tone_scenes_get(preset, scene, SceneValues))
    {
        ESP_LOGW(TAG, "Scene %d of preset %d not loaded", (int)scene, (int)preset);
        return false;
    }

    if (SavedPreset != active_preset)
    {
        // the parameters are still those of the preset before
        WaitingPreset = preset;
        WaitingScene = scene;
        return true;
    }
    tone_scenes_use(preset, scene);
    return start_sending(SceneValues, true, 0, TONEX_PARAM_LAST);
}

void tone_snapshot_check_active(uint16_t active_preset)
{
    if ((SavedPreset != NO_PRESET) && (active_preset != SavedPreset))
    {
        tone_snapshot_reset();
    }
}

bool tone_snapshot_start_memory(uint16_t active_preset)
{
    if ((SavedPreset != active_preset) || !tone_memory_get(active_preset, SceneValues))
    {
        return false;
    }

    return start_sending(SceneValues, false, 0, TONEX_PARAM_LAST);
}

bool tone_snapshot_start_backup(uint16_t active_preset)
{
    // until the preset is loaded, the parameters are those of the one before
    if ((SavedPreset != active_preset) || !tone_backup_get(active_preset, SceneValues))
    {
        ESP_LOGW(TAG, "No backup of preset %d", (int)active_preset);
        return false;
    }

    tone_scenes_forget_use(active_preset);
    return start_sending(SceneValues, false, 0, TONEX_PARAM_LAST);
}

bool tone_snapshot_start_origin(uint16_t active_preset, tToneEffect effect)
{
    uint16_t first;
    uint16_t end;

    if ((SavedPreset != active_preset) || !tone_origin_get_range(effect, &first, &end)
        || !tone_origin_get(active_preset, tone_backup_get_synced_name(active_preset), SceneValues))
    {
        ESP_LOGW(TAG, "No original tone of preset %d", (int)active_preset);
        return false;
    }
    if (effect == TONE_EFFECT_ALL)
    {
        tone_scenes_forget_use(active_preset);
    }
    return start_sending(SceneValues, false, first, end);
}

bool tone_snapshot_keep_origin(uint16_t active_preset)
{
    return (SavedPreset == active_preset) && !tone_snapshot_is_restoring()
        && tone_origin_keep_current(active_preset, tone_backup_get_synced_name(active_preset));
}

bool tone_snapshot_is_scene(void)
{
    return IsScene;
}

void tone_snapshot_stop(void)
{
    NextIndex = TONEX_PARAM_LAST;
}

bool tone_snapshot_is_restoring(void)
{
    return NextIndex < EndIndex;
}

bool tone_snapshot_get_next_change(uint16_t* index, float* value)
{
    tModellerParameter* param_ptr;
    bool found = false;

    if (tonex_params_get_locked_access(&param_ptr) != ESP_OK)
    {
        NextIndex = TONEX_PARAM_LAST;
        return false;
    }

    while (!found && (NextIndex < EndIndex))
    {
        if (param_ptr[NextIndex].Value != TargetValues[NextIndex])
        {
            *index = NextIndex;
            *value = TargetValues[NextIndex];
            found = true;
        }
        NextIndex++;
    }

    tonex_params_release_locked_access();
    return found;
}
