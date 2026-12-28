#include "sdkconfig.h"


#include "esp_err.h"
#include "lvgl.h"
#include "control.h"
#include "display.h"
#include "display_knob_tap.h"
#include "display_korean.h"
#include "tone_backup.h"
#include "tone_origin.h"
#include "tonex_params.h"
#include "usb_comms.h"

#define DOUBLE_TAP_TIME_MS      450
#define DEFAULT_INPUT_TRIM      0.0f
#define DEFAULT_TUNING          440.0f

static lv_obj_t* last_label = NULL;
static uint32_t last_time;
static uint32_t last_preset;

// BPM and volume have none: a sudden jump of the volume would be too loud
static bool get_first_value(uint16_t param, float* value)
{
    static float values[TONEX_PARAM_LAST];
    uint16_t preset = (uint16_t)control_get_current_preset_index();

    if (param == TONEX_GLOBAL_INPUT_TRIM)
    {
        *value = DEFAULT_INPUT_TRIM;
        return true;
    }
    if (param == TONEX_GLOBAL_TUNING_REFERENCE)
    {
        *value = DEFAULT_TUNING;
        return true;
    }
    if ((param >= TONEX_PARAM_LAST) || !tone_origin_get(preset, tone_backup_get_synced_name(preset), values))
    {
        return false;
    }
    *value = values[param];
    return true;
}

static void reset_value(uint16_t param)
{
    float value;

    if ((param == TONEX_GLOBAL_BPM) || (param == TONEX_GLOBAL_MASTER_VOLUME))
    {
        return;
    }
    if (get_first_value(param, &value))
    {
        usb_modify_parameter(param, value);
    }
    else
    {
        UI_ShowToast((char*)ui_text("No first value"));
    }
}

void display_knob_tapped(lv_obj_t* value_label)
{
    uint32_t preset = control_get_current_preset_index();
    uint16_t param = (uint16_t)(uintptr_t)lv_obj_get_user_data(value_label);
    bool is_second = (last_label == value_label) && (last_preset == preset) && (lv_tick_elaps(last_time) <= DOUBLE_TAP_TIME_MS);

    last_label = is_second ? NULL : value_label;
    last_time = lv_tick_get();
    last_preset = preset;
    // without a parameter, the pedal hasn't sent its values yet
    if (is_second && (param != 0))
    {
        reset_value(param);
    }
}
