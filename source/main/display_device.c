#include "sdkconfig.h"


#include "lvgl.h"
#include "control.h"
#include "display_backup.h"
#include "display_device.h"
#include "display_dialog.h"
#include "display_help.h"
#include "display_language.h"
#include "display_tone_sync.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "display_ws349.h"
#include "ui_language.h"
#include "platform_lcd.h"

#define STEP_WIDTH              80
#define VALUE_WIDTH             96
#define CLOCK_STEP              5           // 0.5 MHz

static lv_obj_t* clock_value;
static uint32_t pixel_clock;
static uint32_t saved_clock;

static void show_clock(void)
{
    lv_label_set_text_fmt(clock_value, "%d", (int)pixel_clock);
}

// the flash is only written once, when the popup closes. Until then, switching off the power brings the old one back
static void popup_deleted(lv_event_t* e)
{
    if (pixel_clock != saved_clock)
    {
        control_set_config_item_int(CONFIG_ITEM_INT_LCD_PANEL_PIXEL_CLOCK, pixel_clock);
        control_save_user_data(0);
    }
}

static void clock_clicked(lv_event_t* e)
{
    int32_t clock = (int32_t)pixel_clock + (int32_t)(intptr_t)lv_event_get_user_data(e);

    pixel_clock = (uint32_t)LV_CLAMP(LCD_PANEL_CONFIG_PIXEL_CLOCK_MIN, clock, LCD_PANEL_CONFIG_PIXEL_CLOCK_MAX);
    platform_set_pixel_clock(pixel_clock);
    show_clock();
}

static void backup_clicked(lv_event_t* e)
{
    display_dialog_close();
    display_backup_open();
}

static void restore_clicked(lv_event_t* e)
{
    display_dialog_close();
    display_backup_open_restore();
}

static void sync_clicked(lv_event_t* e)
{
    display_dialog_close();
    display_tone_sync_open_setting();
}

static void language_clicked(lv_event_t* e)
{
    display_dialog_close();
    display_language_open();
}

static void about_clicked(lv_event_t* e)
{
    display_dialog_close();
    display_about_open();
}

static void reset_confirmed(void)
{
    control_request_config_reset(CONFIG_RESET_ALL);
}

static void reset_clicked(lv_event_t* e)
{
    display_dialog_close();
    display_confirm("Reset all settings?",
        "Settings, favorites, setlist and texts return to default, then it restarts.\n"
        "Tones in the pedal stay.", "Reset", CONFIRM_DANGER, reset_confirmed);
}

static void add_step(lv_obj_t* row, const char* icon, lv_coord_t x, int32_t step)
{
    lv_obj_t* button = display_create_tool(row, icon, "", x, STEP_WIDTH, DIALOG_ROW_HEIGHT, display_dialog_close_clicked);

    lv_obj_remove_event_cb(button, display_dialog_close_clicked);
    lv_obj_add_event_cb(button, clock_clicked, LV_EVENT_CLICKED, (void*)(intptr_t)step);
    lv_obj_set_style_text_color(lv_obj_get_child(button, 0), lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
}

static void add_clock_row(lv_obj_t* card)
{
    lv_obj_t* row = display_create_box(card, 0, 0, DIALOG_WIDTH, DIALOG_ROW_HEIGHT);
    lv_coord_t right = DIALOG_WIDTH - DIALOG_PADDING / 2 - STEP_WIDTH;

    lv_obj_align(display_create_label(row, "LCD Pixel Clock", COLOR_TEXT), LV_ALIGN_LEFT_MID, DIALOG_PADDING, 0);
    add_step(row, LV_SYMBOL_MINUS, right - VALUE_WIDTH - STEP_WIDTH, -CLOCK_STEP);
    add_step(row, LV_SYMBOL_PLUS, right, CLOCK_STEP);

    clock_value = display_create_label(row, "", COLOR_ACCENT);
    lv_obj_set_width(clock_value, VALUE_WIDTH);
    lv_obj_set_style_text_align(clock_value, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(clock_value, LV_ALIGN_LEFT_MID, right - VALUE_WIDTH, 0);
    show_clock();
}

static lv_obj_t* add_pair(lv_obj_t* card)
{
    return display_create_box(card, 0, 0, DIALOG_WIDTH, DIALOG_ROW_HEIGHT);
}

static void add_half(lv_obj_t* pair, bool is_right, const char* text, uint32_t color, lv_event_cb_t callback)
{
    lv_obj_t* button = display_dialog_add_row(pair, text, color, callback);

    lv_obj_set_width(button, DIALOG_WIDTH / 2);
    if (is_right)
    {
        lv_obj_set_x(button, DIALOG_WIDTH / 2);
        display_tool_add_line(button);
    }
}

#ifdef HAS_WS349_UI
static void strip_device(lv_obj_t* card)
{
    // The strip uses a fixed SPI panel, so the WS43B pixel clock is omitted.
    lv_obj_set_layout(card, 0);
    lv_obj_set_size(card, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x0d1012), 0);
    lv_obj_t* title = display_create_label(card, ui_language_is_english() ? "Device settings" : "기기 설정", COLOR_TEXT);
    lv_obj_set_style_text_font(title, &strip_small, 0);
    lv_obj_set_pos(title, strip_x(14), strip_y(28) - strip_small.line_height/2);
    ws349_guard_button(ws349_key(card, 526, 6, 108, 44, "Close", display_dialog_close_clicked));
    static const char* const labels[] = {"Back Up All Tones", "Restore from Backup", "If Tones Differ",
        "Language", "About", "Reset All Settings"};
    static const lv_event_cb_t actions[] = {backup_clicked, restore_clicked, sync_clicked,
        language_clicked, about_clicked, reset_clicked};
    for (int i = 0; i < 6; ++i)
    {
        lv_obj_t* button = ws349_key(card, 6 + 211*(i%3), 56 + 58*(i/3), 205, 52, labels[i], actions[i]);
        ws349_guard_button(button);
        lv_obj_t* label = lv_obj_get_child(button, 0);
        if (ui_language_is_english()) lv_obj_set_style_text_font(label, &strip_compact, 0);
        else if (actions[i] == language_clicked) display_set_text(label, "언어 / Language");
        if (actions[i] == reset_clicked) lv_obj_set_style_text_color(label, lv_color_hex(COLOR_DANGER_TEXT), 0);
    }
}
#endif

void display_device_open(void)
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        strip_device(card);
        return;
    }
#endif
    saved_clock = control_get_config_item_int(CONFIG_ITEM_INT_LCD_PANEL_PIXEL_CLOCK);
    pixel_clock = saved_clock;
    lv_obj_add_event_cb(card, popup_deleted, LV_EVENT_DELETE, NULL);

    add_clock_row(card);
    lv_obj_t* pair = add_pair(card);
    add_half(pair, false, "Back Up All Tones", COLOR_TEXT, backup_clicked);
    add_half(pair, true, "Restore from Backup", COLOR_TEXT, restore_clicked);
    pair = add_pair(card);
    add_half(pair, false, "If Tones Differ", COLOR_TEXT, sync_clicked);
    add_half(pair, true, "Language", COLOR_TEXT, language_clicked);
    pair = add_pair(card);
    add_half(pair, false, "About", COLOR_TEXT, about_clicked);
    add_half(pair, true, "Reset All Settings", COLOR_DANGER_TEXT, reset_clicked);
    display_dialog_style_quiet(display_create_button(card, "Close", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}
