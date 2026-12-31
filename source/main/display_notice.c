#include "sdkconfig.h"


#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "usb_comms.h"
#include "display_dialog.h"
#include "display_notice.h"
#include "display_ws349.h"
#include "display_performance.h"
#include "display_preset_list.h"
#include "display_setlist.h"
#include "display_skin_list.h"
#include "display_widgets.h"

#define REFRESH_PERIOD_MS       100
#define SHOWN_MS                1500        // shorter than other messages, as it hides what is at the top
#define NUMBER_LENGTH           12
#define NOTICE_WIDTH            560
#define NUMBER_WIDTH            60
#define NAME_WIDTH              440

// the main screen and performance mode show the preset themselves
static bool is_preset_visible(void)
{
    return (lv_scr_act() == objects.screen1) && !display_preset_list_is_open() && !display_setlist_is_open() && !display_skin_list_is_open();
}

// always the same size, with the number at the same place, so that it is calm while going through the presets
static void show_preset(uint32_t preset)
{
    char name[MAX_PRESET_NAME_LENGTH];
    char number[NUMBER_LENGTH];

    control_get_preset_name((uint8_t)preset, name);
    lv_snprintf(number, sizeof(number), "%d", (int)control_get_current_preset_order_index() + usb_get_first_preset_index_for_connected_modeller());

#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        ws349_toast(name, number, SHOWN_MS);
        return;
    }
#endif
    lv_obj_t* number_label = display_toast(number);
    lv_obj_t* toast = lv_obj_get_parent(number_label);
    lv_obj_set_style_text_font(number_label, &ui_font_30, LV_PART_MAIN);
    lv_obj_set_width(toast, NOTICE_WIDTH);
    lv_obj_del_delayed(toast, SHOWN_MS);

    lv_obj_t* name_label = lv_label_create(toast);
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_DOT);
    lv_label_set_text(name_label, name);
    lv_obj_set_style_text_font(name_label, &ui_font_30, LV_PART_MAIN);
    lv_obj_set_style_text_color(name_label, lv_color_hex(COLOR_ON_LIGHT), LV_PART_MAIN);
    lv_obj_set_pos(name_label, NUMBER_WIDTH, 0);
    lv_obj_set_size(name_label, NAME_WIDTH, ui_font_30.line_height);
}

static void refresh(lv_timer_t* timer)
{
    static uint32_t last = UINT32_MAX;
    static uint32_t told = UINT32_MAX;
    // not its number, which also changes when the presets are put in another order
    uint32_t now = control_get_current_preset_index();

    // the name comes right after the number, so wait until the next time
    bool is_settled = (now == last);
    last = now;
    if (!is_settled || (now == told))
    {
        return;
    }

    bool is_first = (told == UINT32_MAX);
    told = now;
    if (!is_first && !is_preset_visible())
    {
        show_preset(now);
    }
}

void display_notice_init(void)
{
    lv_timer_create(refresh, REFRESH_PERIOD_MS, NULL);
}
