#include "sdkconfig.h"


#include <math.h>
#include <string.h>
#include "esp_err.h"
#include "esp_log.h"
#include "lvgl.h"
#include "actions.h"
#include "control.h"
#include "tonex_params.h"
#include "usb_comms.h"
#include "display_param.h"
#include "display_slider.h"

#define MAX_SLIDERS     4

typedef struct
{
    tParamSlider parts;
    uint16_t param;
    const char* unit;
} tBinding;

static const char* TAG = "app_param";

static tBinding Bindings[MAX_SLIDERS];
static uint8_t binding_count;

bool display_param_get(uint16_t param, float* value)
{
    tModellerParameter* params;

    if (tonex_params_get_locked_access(&params) != ESP_OK)
    {
        return false;
    }
    *value = params[param].Value;
    tonex_params_release_locked_access();
    return true;
}

static void set_range(lv_obj_t* slider, uint16_t param)
{
    tModellerParameter* params;

    if (tonex_params_get_locked_access(&params) == ESP_OK)
    {
        lv_slider_set_range(slider, lroundf(params[param].Min), lroundf(params[param].Max));
        tonex_params_release_locked_access();
    }
}

static void show_value(const tBinding* binding)
{
    float value;
    char text[16];

    if (!display_param_get(binding->param, &value))
    {
        return;
    }

    int32_t number = lroundf(value);
    if (number != lv_slider_get_value(binding->parts.slider))
    {
        lv_slider_set_value(binding->parts.slider, number, LV_ANIM_OFF);
    }

    lv_snprintf(text, sizeof(text), "%d%s", (int)number, binding->unit);
    if (strcmp(text, lv_label_get_text(binding->parts.label)) != 0)
    {
        lv_label_set_text(binding->parts.label, text);
    }
}

tParamSlider display_param_create(lv_obj_t* parent, uint16_t param, const char* unit)
{
    tParamSlider parts = {lv_slider_create(parent), lv_label_create(parent)};

    if (binding_count >= MAX_SLIDERS)
    {
        ESP_LOGE(TAG, "Too many sliders");
        return parts;
    }

    tBinding* binding = &Bindings[binding_count++];
    *binding = (tBinding){parts, param, unit};
    set_range(parts.slider, param);
    lv_obj_add_event_cb(parts.slider, action_slider_event, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(parts.slider, action_slider_event, LV_EVENT_RELEASED, NULL);
    // the same as for the other values, see display_tonex.c
    lv_obj_set_user_data(parts.label, (void*)(uintptr_t)param);
    show_value(binding);
    return parts;
}

bool display_param_send(lv_obj_t* slider)
{
    for (uint8_t index = 0; index < binding_count; index++)
    {
        if (Bindings[index].parts.slider == slider)
        {
            usb_modify_parameter(Bindings[index].param, lv_slider_get_value(slider));
            return true;
        }
    }
    return false;
}

void display_param_refresh(void)
{
    if (display_slider_is_turning())
    {
        return;
    }
    for (uint8_t index = 0; index < binding_count; index++)
    {
        show_value(&Bindings[index]);
    }
}
