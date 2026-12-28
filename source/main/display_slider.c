/*
 Sends the value of a slider to the pedal, while it is turned and when it has settled
*/

#include "sdkconfig.h"


#include "lvgl.h"
#include "esp_err.h"
#include "screens.h"
#include "actions.h"
#include "control.h"
#include "usb_comms.h"
#include "display_param.h"
#include "display_slider.h"

#define SLIDER_STOP_DELAY       225     // msec
#define SLIDER_SEND_INTERVAL    50      // msec
#define SLIDER_SETTLE_TIME      400     // msec. Longer than the stop delay, so that the last value has reached the pedal

static lv_timer_t* stop_timer = NULL;
static lv_obj_t* active_slider = NULL;
static uint32_t last_change_time;
static uint32_t last_send_time;
static uint32_t turned_preset;
static bool has_turned = false;

static bool is_same_preset(void)
{
    return control_get_current_preset_index() == turned_preset;
}

static void send_value(lv_obj_t* slider)
{
    // the value belongs to the preset that was active when the slider was turned
    if (!is_same_preset())
    {
        return;
    }

    last_send_time = lv_tick_get();
    if (display_param_send(slider))
    {
        return;
    }

    lv_event_t event;
    lv_memset_00(&event, sizeof(event));
    event.target = slider;
    event.current_target = slider;
    event.code = LV_EVENT_RELEASED;
    action_parameter_changed(&event);
}

static void finish_turning(void)
{
    lv_obj_t* slider = active_slider;

    lv_timer_del(stop_timer);
    stop_timer = NULL;
    active_slider = NULL;
    send_value(slider);
}

static void stop_timer_callback(lv_timer_t* timer)
{
    finish_turning();
}

static bool can_send_while_turning(const lv_obj_t* slider)
{
    // the global values make the pedal load its whole state or need a pause, so they are sent once at the end
    return (usb_get_connected_modeller_type() == AMP_MODELLER_TONEX_ONE)
        && (slider != objects.ui_bpm_slider) && (slider != objects.ui_input_trim_slider)
        && (slider != objects.ui_tuning_reference_slider) && (slider != objects.ui_volume_slider);
}

bool display_slider_is_turning(void)
{
    return has_turned && is_same_preset() && (lv_tick_elaps(last_change_time) < SLIDER_SETTLE_TIME);
}

void action_slider_event(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* slider = lv_event_get_target(e);

    if (code == LV_EVENT_VALUE_CHANGED)
    {
        active_slider = slider;
        last_change_time = lv_tick_get();
        turned_preset = control_get_current_preset_index();
        has_turned = true;

        if (stop_timer != NULL)
        {
            lv_timer_reset(stop_timer);
        }
        else
        {
            stop_timer = lv_timer_create(stop_timer_callback, SLIDER_STOP_DELAY, NULL);
        }

        if (can_send_while_turning(slider) && (lv_tick_elaps(last_send_time) >= SLIDER_SEND_INTERVAL))
        {
            send_value(slider);
        }
    }
    else if ((code == LV_EVENT_RELEASED) && (stop_timer != NULL) && (active_slider == slider))
    {
        finish_turning();
    }
}
