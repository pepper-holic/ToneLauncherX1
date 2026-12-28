#include "sdkconfig.h"


#include <stdbool.h>
#include <string.h>
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "setlist.h"
#include "usb_comms.h"
#include "display_korean.h"
#include "display_lock.h"
#include "display_setlist.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "display_performance.h"
#include "display_scene_row.h"
#include "fonts/ui_fonts.h"

#define REFRESH_PERIOD_MS       100
#define NO_PRESET               UINT32_MAX
#define SIDE_BUTTON_WIDTH       300
#define EXIT_BUTTON_WIDTH       200
#define BUTTON_HEIGHT           120
#define CORNER_WIDTH            160
#define SCENES_TOP              228
#define SONG_TOP                68
#define SONG_WIDTH              250         // left and right of the number
#define NO_POSITION             -2

static lv_obj_t* overlay = NULL;
static lv_obj_t* number_label;
static lv_obj_t* name_label;
static lv_obj_t* setlist_button;
static lv_obj_t* position_label;
static lv_obj_t* next_label;
static lv_timer_t* refresh_timer;
static uint32_t shown_index;
static char shown_name[MAX_PRESET_NAME_LENGTH];
static int shown_position;
static uint8_t shown_count;

// where the show is, and what comes next
static void refresh_setlist(void)
{
    char text[MAX_PRESET_NAME_LENGTH] = "";
    int position = setlist_is_started() ? setlist_get_position() : NO_POSITION;
    uint8_t count = setlist_get_count();
    uint8_t next;

    if ((position == shown_position) && (count == shown_count))
    {
        return;
    }

    shown_position = position;
    shown_count = count;
    display_tool_set_lit(setlist_button, position != NO_POSITION);
    if (position == NO_POSITION)
    {
        lv_label_set_text(position_label, "");
        lv_label_set_text(next_label, "");
        return;
    }

    lv_label_set_text_fmt(position_label, "%d / %d", position + 1, count);
    if (setlist_peek_next(control_get_config_item_int(CONFIG_ITEM_LOOP_AROUND), &next))
    {
        control_get_preset_name(next, text);
        lv_label_set_text_fmt(next_label, "%s\n%s", ui_text("Next"), text);
    }
    else
    {
        lv_label_set_text(next_label, ui_text("Last one"));
    }
}

// the preset can also be changed by footswitch, MIDI or the pedal, so this follows the current state
static void refresh(lv_timer_t* timer)
{
    refresh_setlist();

    char name[MAX_PRESET_NAME_LENGTH];
    uint32_t index = control_get_current_preset_order_index();

    control_get_preset_name((uint8_t)control_get_current_preset_index(), name);

    if ((index == shown_index) && (strcmp(name, shown_name) == 0))
    {
        return;
    }

    shown_index = index;
    memcpy((void*)shown_name, (void*)name, sizeof(shown_name));
    lv_label_set_text_fmt(number_label, "%d", (int)index + usb_get_first_preset_index_for_connected_modeller());

    static const lv_font_t* const Fonts[] = {&ui_font_48, &ui_font_34};
    display_fit_text(name_label, name, Fonts, sizeof(Fonts) / sizeof(Fonts[0]), LV_HOR_RES - 2 * SCREEN_MARGIN, ui_font_48.line_height);
}

static void previous_clicked(lv_event_t* e)
{
    control_request_preset_down();
}

static void next_clicked(lv_event_t* e)
{
    control_request_preset_up();
}

static void exit_clicked(lv_event_t* e)
{
    // needs a long press, see below
}

static void exit_long_pressed(lv_event_t* e)
{
    if (overlay != NULL)
    {
        lv_timer_del(refresh_timer);
        lv_obj_del_async(overlay);
        overlay = NULL;
        // the footswitches go through all presets again
        setlist_stop();

        // or the finger would press the button of the main screen below
        lv_indev_wait_release(lv_indev_get_act());
    }
}

static void setlist_clicked(lv_event_t* e)
{
    display_setlist_open();
}

static void lock_clicked(lv_event_t* e)
{
    display_lock_open(objects.screen1, BUTTON_HEIGHT + SCREEN_MARGIN);
}

// left and right of the large number
static void create_corners(void)
{
    lv_coord_t right = LV_HOR_RES - 2 * SCREEN_MARGIN;

    setlist_button = display_create_tool(overlay, LV_SYMBOL_LIST, "Setlist", 0, CORNER_WIDTH, BAR_HEIGHT, setlist_clicked);
    display_create_tool(overlay, "", "Lock", right - CORNER_WIDTH, CORNER_WIDTH, BAR_HEIGHT, lock_clicked);

    position_label = lv_label_create(overlay);
    lv_obj_set_pos(position_label, 0, SONG_TOP);
    lv_obj_set_width(position_label, CORNER_WIDTH);
    lv_obj_set_style_text_align(position_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(position_label, &ui_font_34, LV_PART_MAIN);
    lv_obj_set_style_text_color(position_label, lv_color_hex(COLOR_TEXT), LV_PART_MAIN);

    next_label = display_create_label(overlay, "", COLOR_SOFT);
    lv_label_set_long_mode(next_label, LV_LABEL_LONG_DOT);
    lv_obj_set_size(next_label, SONG_WIDTH, 3 * ui_font_korean_24.line_height);
    lv_obj_set_pos(next_label, right - SONG_WIDTH, SONG_TOP);
    lv_obj_set_style_text_align(next_label, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
}

bool display_performance_is_open(void)
{
    return overlay != NULL;
}

void display_performance_open(void)
{
    if (overlay != NULL)
    {
        return;
    }

    overlay = display_create_overlay(objects.screen1);
    lv_obj_set_style_bg_color(overlay, lv_color_black(), LV_PART_MAIN);

    number_label = lv_label_create(overlay);
    lv_obj_set_style_text_font(number_label, &ui_font_digits_160, LV_PART_MAIN);
    lv_obj_set_style_text_color(number_label, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_align(number_label, LV_ALIGN_TOP_MID, 0, 0);

    name_label = lv_label_create(overlay);
    lv_obj_set_width(name_label, lv_pct(100));
    lv_label_set_long_mode(name_label, LV_LABEL_LONG_DOT);
    lv_obj_set_height(name_label, ui_font_48.line_height);
    lv_obj_set_style_text_align(name_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(name_label, &ui_font_48, LV_PART_MAIN);
    lv_obj_set_style_text_color(name_label, lv_color_hex(COLOR_TEXT), LV_PART_MAIN);
    lv_obj_align(name_label, LV_ALIGN_TOP_MID, 0, 162);

    create_corners();
    display_scene_row_create(overlay, &(lv_area_t){0, SCENES_TOP, LV_HOR_RES - 2 * SCREEN_MARGIN - 1, SCENES_TOP + SCENE_ROW_HEIGHT - 1},
        SCENE_ROW_PICK);

    lv_obj_t* bar = display_create_bar(overlay, LV_VER_RES - BUTTON_HEIGHT - SCREEN_MARGIN, BUTTON_HEIGHT, false);
    lv_obj_set_x(bar, -SCREEN_MARGIN);
    display_create_icon_tool(bar, LV_SYMBOL_PREV, "Previous", 0, SIDE_BUTTON_WIDTH, BUTTON_HEIGHT, previous_clicked);
    lv_obj_t* exit = display_create_icon_tool(bar, LV_SYMBOL_CLOSE, "Hold to exit", SIDE_BUTTON_WIDTH, EXIT_BUTTON_WIDTH, BUTTON_HEIGHT, exit_clicked);
    display_tool_add_line(exit);
    lv_obj_set_style_text_color(lv_obj_get_child(exit, 0), lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
    lv_obj_set_style_text_color(lv_obj_get_child(exit, 1), lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
    display_tool_add_line(display_create_icon_tool(bar, LV_SYMBOL_NEXT, "Next", SIDE_BUTTON_WIDTH + EXIT_BUTTON_WIDTH, SIDE_BUTTON_WIDTH, BUTTON_HEIGHT,
        next_clicked));
    lv_obj_add_event_cb(exit, exit_long_pressed, LV_EVENT_LONG_PRESSED, NULL);

    shown_index = NO_PRESET;
    shown_position = NO_POSITION - 1;
    refresh_timer = lv_timer_create(refresh, REFRESH_PERIOD_MS, NULL);
    refresh(NULL);
}
