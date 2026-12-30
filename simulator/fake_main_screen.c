// What display.c does for the main screen: the skins from the flash partition and the taps on the icons
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lvgl.h"
#include "screens.h"
#include "actions.h"
#include "fake_controller.h"
#include "control.h"
#include "skin_image.h"
#include "cabinet_choice.h"

typedef struct
{
    lv_obj_t** icon;
    lv_obj_t** enable_switch;
    uint16_t tab;
} tIcon;

// in the order of the tabs
static const tIcon Icons[] = {
    {&objects.ui_icon_gate, &objects.ui_noise_gate_switch, 0}, {&objects.ui_icon_comp, &objects.ui_compressor_enable_switch, 1},
    {&objects.ui_icon_amp, &objects.ui_amp_enable_switch, 2}, {&objects.ui_icon_cab, NULL, 2}, {&objects.ui_icon_eq, NULL, 3},
    {&objects.ui_icon_mod, &objects.ui_modulation_enable_switch, 4}, {&objects.ui_icon_delay, &objects.ui_delay_enable_switch, 5},
    {&objects.ui_icon_reverb, &objects.ui_reverb_enable_switch, 6},
};

bool fake_controller_show_skin(uint32_t skin)
{
    return skin < SKIN_MAX && skin_image_show(objects.ui_skin_image, (uint8_t)skin);
}

void action_effect_icon_clicked(lv_event_t* e)
{
    for (int i = 0; i < sizeof(Icons) / sizeof(Icons[0]); i++)
    {
        if (lv_event_get_target(e) != *Icons[i].icon)
        {
            continue;
        }
        if (lv_event_get_code(e) == LV_EVENT_LONG_PRESSED)
        {
            action_show_settings_page(e);
            lv_tabview_set_act(objects.ui_settings_tab_view, Icons[i].tab, LV_ANIM_OFF);
        }
        else if (Icons[i].enable_switch == NULL)
        {
            float type = lv_dropdown_get_selected(objects.ui_cabinet_model_dropdown);
            lv_dropdown_set_selected(objects.ui_cabinet_model_dropdown, (uint16_t)cabinet_choice_toggle((uint16_t)control_get_current_preset_index(), type));
        }
        else if (lv_obj_has_state(*Icons[i].enable_switch, LV_STATE_CHECKED))
        {
            lv_obj_clear_state(*Icons[i].enable_switch, LV_STATE_CHECKED);
        }
        else
        {
            lv_obj_add_state(*Icons[i].enable_switch, LV_STATE_CHECKED);
        }
    }
}
