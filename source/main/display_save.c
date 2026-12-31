#include "sdkconfig.h"


#include "lvgl.h"
#include "usb_comms.h"
#include "display_dialog.h"
#include "display_save.h"
#include "display_scene_row.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "display_ws349.h"

static void reset_point_clicked(lv_event_t* e)
{
    display_dialog_close();
    if (display_dialog_check_preset())
    {
        usb_request_keep_tone();
    }
}

void display_save_open(void)
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        ws349_card(card, "Save this tone where?", NULL);
        ws349_guard_button(ws349_key(card, 526, 5, 108, 44, "Cancel", display_dialog_close_clicked));
        lv_area_t area = {strip_x(6), strip_y(55), strip_x(634)-1, strip_y(106)-1};
        display_scene_row_create(card, &area, SCENE_ROW_SAVE);
        lv_obj_t* hint = ws349_text(card, "A tone that is there already is replaced.", 10, 122, COLOR_SOFT);
        lv_obj_set_style_text_font(hint, &strip_compact, 0);
        lv_obj_set_width(hint, strip_x(305));
        ws349_guard_button(ws349_key(card, 321, 113, 313, 52, "As the tone for a reset", reset_point_clicked));
        return;
    }
#endif
    display_dialog_add_text(card, "Save this tone where?", "A tone that is there already is replaced.");
    lv_obj_t* box = display_create_box(card, 0, 0, DIALOG_WIDTH, SCENE_ROW_HEIGHT + DIALOG_PADDING);
    display_scene_row_create(box, &(lv_area_t){DIALOG_PADDING, 0, DIALOG_WIDTH - DIALOG_PADDING - 1, SCENE_ROW_HEIGHT - 1}, SCENE_ROW_SAVE);
    display_dialog_add_row(card, "As the tone for a reset", COLOR_TEXT, reset_point_clicked);
    display_dialog_style_quiet(display_create_button(card, "Cancel", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}

static void save_clicked(lv_event_t* e)
{
    display_save_open();
}

void display_save_create_button(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t width, lv_coord_t height)
{
    lv_obj_t* button = display_create_tool(parent, LV_SYMBOL_SAVE, "Save", x, width, height, save_clicked);

    lv_obj_set_y(button, y);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(button, lv_color_hex(COLOR_BUTTON), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(button, lv_color_hex(COLOR_DARK_PANEL), LV_PART_MAIN | LV_STATE_PRESSED);
    display_tool_light_icon(button, LV_SYMBOL_SAVE, "Save");
}
