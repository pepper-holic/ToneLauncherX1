/*
 Full screen preset list with favourites
*/

#include "sdkconfig.h"


#include <stdbool.h>
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "usb_comms.h"
#include "preset_favorites.h"
#include "display_help.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "display_performance.h"
#include "display_preset_list.h"
#include "fonts/ui_fonts.h"

#define LIST_ROW_HEIGHT         64
#define NUMBER_WIDTH            56
#define HINT_TOP                180
#define STAR_WIDTH              90
#define PERFORM_WIDTH           150
#define FAVORITES_WIDTH         150
#define MARK_WIDTH              4
#define SYMBOL_STAR_ON          "★"
#define SYMBOL_STAR_OFF         "☆"

static lv_obj_t* overlay = NULL;
static lv_obj_t* list;
static bool is_favorites_only = false;

static void close_list(void)
{
    if (overlay != NULL)
    {
        // async, as this is called from an event of one of its children
        lv_obj_del_async(overlay);
        overlay = NULL;
    }
}

static void close_clicked(lv_event_t* e)
{
    close_list();
}

static void perform_clicked(lv_event_t* e)
{
    close_list();
    display_performance_open();
}

static void row_clicked(lv_event_t* e)
{
    uint8_t order_index = (uint8_t)(uintptr_t)lv_event_get_user_data(e);

    control_request_preset_index(order_index);
    close_list();
}

static void show_star(lv_obj_t* label, bool is_favorite)
{
    lv_label_set_text_static(label, is_favorite ? SYMBOL_STAR_ON : SYMBOL_STAR_OFF);
    lv_obj_set_style_text_color(label, lv_color_hex(is_favorite ? COLOR_ACCENT : COLOR_MUTED), LV_PART_MAIN);
}

static void star_clicked(lv_event_t* e)
{
    uint8_t preset = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    bool is_favorite = !preset_favorites_is_set(preset);

    preset_favorites_set(preset, is_favorite);
    control_request_save_favorites();
    show_star(lv_obj_get_child(lv_event_get_current_target(e), 0), is_favorite);
}

static lv_obj_t* add_row(uint8_t order_index, bool is_current)
{
    uint8_t preset = control_get_preset_order()[order_index];
    char name[MAX_PRESET_NAME_LENGTH];

    control_get_preset_name(preset, name);
    lv_obj_t* row = lv_list_add_btn(list, NULL, name);
    lv_obj_set_height(row, LIST_ROW_HEIGHT);
    lv_obj_set_style_pad_ver(row, 0, LV_PART_MAIN);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(row, lv_color_hex(is_current ? COLOR_PANEL : COLOR_BACKGROUND), LV_PART_MAIN);
    lv_obj_set_style_radius(row, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(row, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(row, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);
    lv_obj_set_style_pad_left(row, SCREEN_MARGIN, LV_PART_MAIN);
    lv_obj_set_style_text_color(row, lv_color_hex(is_current ? COLOR_ACCENT : COLOR_TEXT), LV_PART_MAIN);
    lv_obj_add_event_cb(row, row_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)order_index);

    // all names start at the same place
    lv_obj_t* number = lv_label_create(row);
    lv_label_set_text_fmt(number, "%d", (int)order_index + usb_get_first_preset_index_for_connected_modeller());
    lv_obj_set_width(number, NUMBER_WIDTH);
    lv_obj_set_style_text_color(number, lv_color_hex(is_current ? COLOR_ACCENT : COLOR_MUTED), LV_PART_MAIN);
    lv_obj_move_to_index(number, 0);

    // own click target, so that the star doesn't select the preset
    lv_obj_t* star = lv_obj_create(row);
    lv_obj_remove_style_all(star);
    lv_obj_set_size(star, STAR_WIDTH, LIST_ROW_HEIGHT);
    lv_obj_add_event_cb(star, star_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)preset);

    lv_obj_t* star_label = lv_label_create(star);
    lv_obj_set_style_text_font(star_label, &ui_font_korean_24, LV_PART_MAIN);
    show_star(star_label, preset_favorites_is_set(preset));
    lv_obj_center(star_label);

    if (is_current)
    {
        lv_obj_t* mark = display_create_box(row, -SCREEN_MARGIN, 0, MARK_WIDTH, LIST_ROW_HEIGHT);
        lv_obj_add_flag(mark, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_set_style_bg_opa(mark, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_bg_color(mark, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    }
    return row;
}

static void fill_list(void)
{
    uint8_t preset_count = usb_get_max_presets_for_connected_modeller();
    uint32_t current = control_get_current_preset_order_index();
    lv_obj_t* current_row = NULL;

    lv_obj_clean(list);

    for (uint8_t index = 0; index < preset_count; index++)
    {
        if (is_favorites_only && !preset_favorites_is_set(control_get_preset_order()[index]))
        {
            continue;
        }

        lv_obj_t* row = add_row(index, index == current);
        if (index == current)
        {
            current_row = row;
        }
    }

    if (is_favorites_only && (lv_obj_get_child_cnt(list) == 0))
    {
        lv_obj_t* hint = display_create_label(list, "No favorites yet. Tap a star in the list.", COLOR_SOFT);
        lv_obj_set_width(hint, lv_pct(100));
        lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_style_pad_top(hint, HINT_TOP, LV_PART_MAIN);
    }

    lv_obj_update_layout(list);
    lv_obj_scroll_to_y(list, 0, LV_ANIM_OFF);
    if (current_row != NULL)
    {
        lv_obj_scroll_to_view(current_row, LV_ANIM_OFF);
    }
}

static void favorites_clicked(lv_event_t* e)
{
    is_favorites_only = !is_favorites_only;
    display_tool_set_lit(lv_event_get_current_target(e), is_favorites_only);
    fill_list();
}

static void help_clicked(lv_event_t* e)
{
    display_help_open(HELP_LIST);
}

bool display_preset_list_is_open(void)
{
    return overlay != NULL;
}

void display_preset_list_open(void)
{
    if (overlay != NULL)
    {
        return;
    }

    overlay = display_create_overlay(objects.screen1);

    display_create_header(overlay, "Select Preset", close_clicked);
    display_create_header_button(overlay, LV_SYMBOL_PLAY, "Perform", HEADER_CLOSE_WIDTH, PERFORM_WIDTH, perform_clicked);
    lv_obj_t* favorites = display_create_header_button(overlay, SYMBOL_STAR_ON, "Favorites", HEADER_CLOSE_WIDTH + PERFORM_WIDTH, FAVORITES_WIDTH, favorites_clicked);
    display_tool_set_lit(favorites, is_favorites_only);
    display_create_help_button(overlay, HEADER_CLOSE_WIDTH + PERFORM_WIDTH + FAVORITES_WIDTH, help_clicked);

    list = lv_list_create(overlay);
    lv_obj_set_size(list, lv_pct(100), LV_VER_RES - HEADER_HEIGHT);
    lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(list, lv_color_hex(COLOR_BACKGROUND), LV_PART_MAIN);
    lv_obj_set_style_radius(list, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(list, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(list, 0, LV_PART_MAIN);
    lv_obj_set_style_text_font(list, &ui_font_korean_24, LV_PART_MAIN);

    fill_list();
}
