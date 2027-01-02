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
#include "display_setlist_rows.h"
#include "display_setlists.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "display_ws349.h"
#include "fonts/ui_fonts.h"

#define REFRESH_PERIOD_MS       500
#define CHOOSER_LEFT            160
#define CHOOSER_WIDTH           190
#define PLUS_WIDTH              52
#define COLUMN_WIDTH            440         // of the setlist
#define PRESETS_WIDTH           (LV_HOR_RES - COLUMN_WIDTH)
#define START_WIDTH             130
#define CLEAR_WIDTH             130

static lv_obj_t* overlay = NULL;
static lv_obj_t* list;
static lv_obj_t* start_button;
static lv_obj_t* chooser;
static lv_timer_t* refresh_timer;
static uint32_t shown_version;

static void close_clicked(lv_event_t* e)
{
    if (overlay != NULL)
    {
        lv_timer_del(refresh_timer);
        lv_obj_del_async(overlay);
        overlay = NULL;
    }
}

static void show_start_button(void)
{
    bool is_started = setlist_is_started();

#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        display_set_text(lv_obj_get_child(start_button, 0), ui_text(is_started ? "Stop" : "Start"));
        display_style_lit(start_button, is_started);
        return;
    }
#endif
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

static void fill_list(void)
{
    shown_version = setlist_get_version();
    display_setlist_rows_show();
}

static void list_changed(void)
{
    control_request_save_setlist();
    fill_list();
    show_start_button();
}

static void show_chooser(void)
{
    char name[SETLIST_TEXT_LENGTH + 16];

    if (chooser == NULL)
    {
        return;
    }

    display_setlists_get_name(setlist_get_selected(), name, sizeof(name));
    lv_label_set_text_fmt(lv_obj_get_child(chooser, 0), "%s  " LV_SYMBOL_DOWN, name);
}

static void list_chosen(void)
{
    list_changed();
    show_chooser();
}

// the web page can change it too
static void refresh(lv_timer_t* timer)
{
    if (setlist_get_version() != shown_version)
    {
        fill_list();
        show_chooser();
        show_start_button();
    }
}

static void chooser_clicked(lv_event_t* e)
{
    display_setlists_open(list_chosen);
}

static void create_chooser(void)
{
    chooser = display_create_tool(overlay, "", "", CHOOSER_LEFT, CHOOSER_WIDTH, HEADER_HEIGHT - 1, chooser_clicked);
    lv_obj_t* label = lv_obj_get_child(chooser, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_size(label, CHOOSER_WIDTH - 2 * SCREEN_MARGIN, ui_font_korean_20.line_height);
    show_chooser();
}

static void clear_confirmed(void)
{
    setlist_replace(NULL, 0);
    list_changed();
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

static void help_clicked(lv_event_t* e)
{
    display_help_open(HELP_SETLIST);
}

static lv_obj_t* create_column(lv_coord_t x, lv_coord_t width)
{
    lv_obj_t* column = display_create_box(overlay, x, SETLIST_ROWS_TOP, width, LV_VER_RES - SETLIST_ROWS_TOP);

    lv_obj_add_flag(column, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(column, LV_DIR_VER);
    return column;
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
        lv_obj_t* row = display_setlist_create_row(column, index, PRESETS_WIDTH, index + usb_get_first_preset_index_for_connected_modeller(), preset, PLUS_WIDTH);

        display_style_flat(row);
        lv_obj_set_style_border_width(row, 1, LV_PART_MAIN);
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(row, DISPLAY_TAP_TARGET);
        lv_obj_add_event_cb(row, add_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)preset);
        lv_obj_t* plus = display_create_label(row, LV_SYMBOL_PLUS, COLOR_ACCENT);
#ifdef HAS_WS349_UI
        if (ws349_active()) lv_obj_set_style_text_font(plus, &strip_small, 0);
#endif
        lv_obj_align(plus, LV_ALIGN_RIGHT_MID, -SCREEN_MARGIN, 0);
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
#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        lv_obj_set_style_pad_all(overlay, 0, 0);
        ws349_text(overlay, "Setlist", 12, 13, COLOR_TEXT);
        ws349_guard_button(ws349_key(overlay, 206, 3, 58, 43, "?", help_clicked));
        ws349_guard_button(ws349_key(overlay, 270, 3, 124, 43, "Clear", clear_clicked));
        start_button = ws349_key(overlay, 400, 3, 124, 43, "Start", start_clicked);
        ws349_guard_button(start_button);
        ws349_guard_button(ws349_key(overlay, 530, 3, 104, 43, "Close", close_clicked));
    }
    else
#endif
    {
        display_create_header(overlay, "Setlist", close_clicked);
        start_button = display_create_header_button(overlay, LV_SYMBOL_PLAY, "Start", HEADER_CLOSE_WIDTH, START_WIDTH, start_clicked);
        display_create_header_button(overlay, LV_SYMBOL_TRASH, "Clear", HEADER_CLOSE_WIDTH + START_WIDTH, CLEAR_WIDTH, clear_clicked);
        display_create_help_button(overlay, HEADER_CLOSE_WIDTH + START_WIDTH + CLEAR_WIDTH, help_clicked);
    }
    show_start_button();
    chooser = NULL;
#ifdef HAS_WS349_UI
    if (!ws349_active())
#endif
        create_chooser();

    create_presets();
    list = create_column(0, COLUMN_WIDTH);
    display_setlist_rows_create(list, COLUMN_WIDTH, list_changed);
    fill_list();
    refresh_timer = lv_timer_create(refresh, REFRESH_PERIOD_MS, NULL);
}
