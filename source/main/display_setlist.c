#include "sdkconfig.h"


#include <stdint.h>
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "display.h"
#include "setlist.h"
#include "usb_comms.h"
#include "display_dialog.h"
#include "display_help.h"
#include "display_korean.h"
#include "display_setlist.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "fonts/ui_fonts.h"

#define ROW_HEIGHT              56
#define NUMBER_WIDTH            44
#define KEY_WIDTH               52
#define COLUMN_WIDTH            440         // of the setlist
#define PRESETS_WIDTH           (LV_HOR_RES - COLUMN_WIDTH)
#define START_WIDTH             130
#define CLEAR_WIDTH             130
#define HINT_TOP                150

static lv_obj_t* overlay = NULL;
static lv_obj_t* list;
static lv_obj_t* start_button;

static void fill_list(void);

static void close_clicked(lv_event_t* e)
{
    if (overlay != NULL)
    {
        lv_obj_del_async(overlay);
        overlay = NULL;
    }
}

static void list_changed(void)
{
    control_request_save_setlist();
    fill_list();
}

static void show_start_button(void)
{
    bool is_started = setlist_is_started();

    display_tool_set_text(start_button, is_started ? LV_SYMBOL_STOP : LV_SYMBOL_PLAY, is_started ? "Stop" : "Start");
    display_tool_set_lit(start_button, is_started);
}

static void start_clicked(lv_event_t* e)
{
    if (setlist_is_started())
    {
        setlist_stop();
        show_start_button();
        return;
    }
    if (setlist_get_count() == 0)
    {
        UI_ShowToast((char*)ui_text("The setlist is empty"));
        return;
    }
    control_request_setlist_start();
    close_clicked(e);
}

static void clear_confirmed(void)
{
    setlist_replace(NULL, 0);
    list_changed();
    show_start_button();
}

static void clear_clicked(lv_event_t* e)
{
    if (setlist_get_count() > 0)
    {
        display_confirm("Clear the setlist?", "The presets themselves stay.", "Clear", CONFIRM_DANGER, clear_confirmed);
    }
}

static void add_clicked(lv_event_t* e)
{
    if (!setlist_add((uint8_t)(uintptr_t)lv_event_get_user_data(e)))
    {
        UI_ShowToast((char*)ui_text("The setlist is full"));
        return;
    }
    list_changed();
    lv_obj_scroll_to_y(list, LV_COORD_MAX, LV_ANIM_OFF);
}

static void remove_clicked(lv_event_t* e)
{
    setlist_remove((uint8_t)(uintptr_t)lv_event_get_user_data(e));
    list_changed();
    show_start_button();
}

static void up_clicked(lv_event_t* e)
{
    setlist_swap_with_next((uint8_t)(uintptr_t)lv_event_get_user_data(e) - 1);
    list_changed();
}

static void down_clicked(lv_event_t* e)
{
    setlist_swap_with_next((uint8_t)(uintptr_t)lv_event_get_user_data(e));
    list_changed();
}

static void help_clicked(lv_event_t* e)
{
    display_help_open(HELP_SETLIST);
}

static lv_obj_t* create_key(lv_obj_t* row, const char* symbol, lv_coord_t x, uint8_t index, lv_event_cb_t callback)
{
    lv_obj_t* key = lv_btn_create(row);

    lv_obj_remove_style_all(key);
    display_style_flat(key);
    lv_obj_set_size(key, KEY_WIDTH, ROW_HEIGHT);
    lv_obj_set_pos(key, x, 0);
    lv_obj_add_event_cb(key, callback, LV_EVENT_CLICKED, (void*)(uintptr_t)index);
    lv_obj_center(display_create_label(key, symbol, COLOR_SOFT));
    return key;
}

static void create_text(lv_obj_t* row, const char* text, lv_coord_t x, lv_coord_t width, uint32_t color)
{
    lv_obj_t* label = lv_label_create(row);

    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_label_set_text(label, text);
    lv_obj_set_size(label, width, ui_font_korean_24.line_height);
    lv_obj_set_pos(label, x, (ROW_HEIGHT - ui_font_korean_24.line_height) / 2);
    lv_obj_set_style_text_font(label, &ui_font_korean_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
}

static lv_obj_t* create_row(lv_obj_t* column, uint8_t index, lv_coord_t width, int number, uint8_t preset, lv_coord_t name_width, bool is_current)
{
    char text[MAX_PRESET_NAME_LENGTH];
    lv_obj_t* row = display_create_box(column, 0, index * ROW_HEIGHT, width, ROW_HEIGHT);

    lv_obj_set_style_border_width(row, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(row, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);

    lv_snprintf(text, sizeof(text), "%d", number);
    create_text(row, text, SCREEN_MARGIN, NUMBER_WIDTH, is_current ? COLOR_ACCENT : COLOR_MUTED);
    control_get_preset_name(preset, text);
    create_text(row, text, SCREEN_MARGIN + NUMBER_WIDTH, name_width, is_current ? COLOR_ACCENT : COLOR_TEXT);
    return row;
}

static lv_obj_t* create_column(lv_coord_t x, lv_coord_t width)
{
    lv_obj_t* column = display_create_box(overlay, x, HEADER_HEIGHT, width, LV_VER_RES - HEADER_HEIGHT);

    lv_obj_add_flag(column, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(column, LV_DIR_VER);
    return column;
}

static void fill_list(void)
{
    uint8_t count = setlist_get_count();
    lv_coord_t scroll = lv_obj_get_scroll_y(list);
    lv_coord_t keys_left = COLUMN_WIDTH - 3 * KEY_WIDTH;

    lv_obj_clean(list);
    for (uint8_t index = 0; index < count; index++)
    {
        bool is_current = setlist_is_started() && (index == setlist_get_position());
        lv_obj_t* row = create_row(list, index, COLUMN_WIDTH, index + 1, setlist_get(index), keys_left - NUMBER_WIDTH - SCREEN_MARGIN, is_current);

        if (index > 0)
        {
            create_key(row, LV_SYMBOL_UP, keys_left, index, up_clicked);
        }
        if (index + 1 < count)
        {
            create_key(row, LV_SYMBOL_DOWN, keys_left + KEY_WIDTH, index, down_clicked);
        }
        create_key(row, LV_SYMBOL_CLOSE, keys_left + 2 * KEY_WIDTH, index, remove_clicked);
    }

    if (count == 0)
    {
        lv_obj_t* hint = display_create_label(list, "Tap the presets on the right\nin the order you play them.", COLOR_SOFT);
        lv_obj_set_width(hint, COLUMN_WIDTH);
        lv_obj_set_y(hint, HINT_TOP);
        lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    }
    lv_obj_update_layout(list);
    lv_obj_scroll_to_y(list, scroll, LV_ANIM_OFF);
}

static void create_presets(void)
{
    uint8_t count = usb_get_max_presets_for_connected_modeller();
    lv_obj_t* column = create_column(COLUMN_WIDTH, PRESETS_WIDTH);

    lv_obj_set_style_bg_opa(column, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(column, lv_color_hex(COLOR_DARK_PANEL), LV_PART_MAIN);
    for (uint8_t index = 0; index < count; index++)
    {
        uint8_t preset = control_get_preset_order()[index];
        lv_obj_t* row = create_row(column, index, PRESETS_WIDTH, index + usb_get_first_preset_index_for_connected_modeller(), preset,
            PRESETS_WIDTH - KEY_WIDTH - NUMBER_WIDTH - SCREEN_MARGIN, false);

        display_style_flat(row);
        lv_obj_set_style_border_width(row, 1, LV_PART_MAIN);
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(row, add_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)preset);
        lv_obj_align(display_create_label(row, LV_SYMBOL_PLUS, COLOR_ACCENT), LV_ALIGN_RIGHT_MID, -SCREEN_MARGIN, 0);
    }
}

bool display_setlist_is_open(void)
{
    return overlay != NULL;
}

void display_setlist_open(void)
{
    if (overlay != NULL)
    {
        return;
    }

    overlay = display_create_overlay(objects.screen1);
    display_create_header(overlay, "Setlist", close_clicked);
    start_button = display_create_header_button(overlay, LV_SYMBOL_PLAY, "Start", HEADER_CLOSE_WIDTH, START_WIDTH, start_clicked);
    display_create_header_button(overlay, LV_SYMBOL_TRASH, "Clear", HEADER_CLOSE_WIDTH + START_WIDTH, CLEAR_WIDTH, clear_clicked);
    display_create_help_button(overlay, HEADER_CLOSE_WIDTH + START_WIDTH + CLEAR_WIDTH, help_clicked);
    show_start_button();

    create_presets();
    list = create_column(0, COLUMN_WIDTH);
    fill_list();
}
