/*
 Extra buttons for the 800x480 touch UI.
 Built at runtime from the objects of screens.c.
*/

#include "sdkconfig.h"


#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "usb_comms.h"
#include "display_knobs.h"
#include "display_knob_zoom.h"
#include "display_device.h"
#include "display_dialog.h"
#include "display_help.h"
#include "display_korean.h"
#include "display_language.h"
#include "display_main.h"
#include "display_menu.h"
#include "display_ws349.h"
#include "display_notice.h"
#include "display_reset.h"
#include "display_save.h"
#include "display_tone_sync.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "ui_language.h"

#define RESET_WIDTH             140
#define UNDO_WIDTH              160
#define SAVE_WIDTH              120
#define HELP_WIDTH              130
#define GLOBAL_TAB              (HELP_GLOBAL - HELP_FIRST_TAB)

static lv_obj_t* reset;
static lv_obj_t* device;
static lv_obj_t* save;
#ifdef HAS_WS349_UI
static lv_obj_t *effect_tools, *global_tools;
#endif

static uint32_t get_tab(void)
{
    return lv_tabview_get_tab_act(objects.ui_settings_tab_view);
}

static void reset_clicked(lv_event_t* e)
{
    display_reset_open((tToneEffect)get_tab());
}

static void undo_confirmed(void)
{
    if (display_dialog_check_preset())
    {
        usb_request_tone_restore();
    }
}

static void undo_clicked(lv_event_t* e)
{
    display_confirm("Undo tone changes?", "Returns this preset to the tone it had when it was selected.",
        "Undo", CONFIRM_NORMAL, undo_confirmed);
}

static void save_clicked(lv_event_t* e)
{
    display_save_open();
}

// of the page that is open
static void help_clicked(lv_event_t* e)
{
    display_help_open(HELP_FIRST_TAB + get_tab());
}

static void device_clicked(lv_event_t* e)
{
    display_device_open();
}

// Global has no tone, but the settings of the device
static void tab_changed(lv_event_t* e)
{
    bool is_global = get_tab() == GLOBAL_TAB;

#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        display_set_hidden(global_tools, !is_global);
        display_set_hidden(effect_tools, is_global);
        return;
    }
#endif
    display_set_hidden(device, !is_global);
    display_set_hidden(reset, is_global);
    display_set_hidden(save, is_global);
}

static void close_clicked(lv_event_t* e)
{
    // the tick of screens.c does the work
    lv_event_send(objects.ui_closeimage, LV_EVENT_PRESSED, NULL);
}

void display_menu_init(void)
{
    display_korean_init();
#ifdef HAS_WS349_UI
    if (!ws349_active())
#endif
        display_knobs_init();

    display_main_init();
    display_tone_sync_init();
    display_notice_init();

#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        lv_obj_t* menu = display_create_box(objects.settings, 0, strip_y(56), LV_HOR_RES, strip_y(116));
        lv_obj_set_style_bg_color(menu, lv_color_hex(0x0d1012), 0);
        lv_obj_set_style_bg_opa(menu, LV_OPA_COVER, 0);
        lv_obj_add_flag(menu, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
        effect_tools = display_create_box(menu, 0, 0, LV_HOR_RES, strip_y(116));
        ws349_key(effect_tools, 6, 18, 150, 70, "Reset", reset_clicked);
        ws349_key(effect_tools, 164, 18, 150, 70, "Undo", undo_clicked);
        ws349_key(effect_tools, 322, 18, 150, 70, "Save", save_clicked);
        ws349_key(effect_tools, 480, 18, 150, 70, "Help", help_clicked);
        global_tools = display_create_box(menu, 0, 0, LV_HOR_RES, strip_y(116));
        const char* title = ui_language_is_english() ? "Device settings" : "기기 설정";
        ws349_guard_button(ws349_key(global_tools, 6, 0, 205, 110, title, device_clicked));
        ws349_guard_button(ws349_key(global_tools, 217, 0, 206, 110, "Undo", undo_clicked));
        ws349_guard_button(ws349_key(global_tools, 429, 0, 205, 110, "Help", help_clicked));
        lv_obj_add_event_cb(objects.settings, tab_changed, LV_EVENT_SCREEN_LOADED, NULL);
        lv_obj_add_event_cb(objects.ui_settings_tab_view, tab_changed, LV_EVENT_VALUE_CHANGED, NULL);
        ws349_knobs_init(menu);
    }
    else
#endif
    {
        lv_obj_t* bar = display_create_bar(objects.settings, LV_VER_RES - BAR_HEIGHT, BAR_HEIGHT, false);
        reset = display_create_tool(bar, LV_SYMBOL_TRASH, "Reset", 0, RESET_WIDTH, BAR_HEIGHT, reset_clicked);
        device = display_create_tool(bar, LV_SYMBOL_SETTINGS, "Device", 0, RESET_WIDTH, BAR_HEIGHT, device_clicked);
        display_tool_add_line(display_create_tool(bar, LV_SYMBOL_REFRESH, "Undo", RESET_WIDTH, UNDO_WIDTH, BAR_HEIGHT, undo_clicked));
        save = display_create_tool(bar, LV_SYMBOL_SAVE, "Save", RESET_WIDTH + UNDO_WIDTH, SAVE_WIDTH, BAR_HEIGHT, save_clicked);
        display_tool_light_icon(save, LV_SYMBOL_SAVE, "Save");
        display_tool_add_line(save);
        lv_obj_add_event_cb(objects.ui_settings_tab_view, tab_changed, LV_EVENT_VALUE_CHANGED, NULL);
        tab_changed(NULL);
        display_tool_add_line(display_create_tool(bar, "?", "Help", LV_HOR_RES - HEADER_CLOSE_WIDTH - HELP_WIDTH, HELP_WIDTH, BAR_HEIGHT, help_clicked));
        display_tool_add_line(display_create_tool(bar, LV_SYMBOL_CLOSE, "Close", LV_HOR_RES - HEADER_CLOSE_WIDTH, HEADER_CLOSE_WIDTH, BAR_HEIGHT, close_clicked));
        display_knob_zoom_guard_toolbar(bar);
        lv_obj_add_flag(objects.ui_closeimage, LV_OBJ_FLAG_HIDDEN);

    }

    // value entry dialog must stay on top of the new buttons
    lv_obj_move_foreground(objects.ui_settings_dialog);

    if (ui_language_get() == LANGUAGE_NONE)
    {
        display_language_open();
    }
}
