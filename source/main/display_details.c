#include "sdkconfig.h"


#include <stdio.h>
#include <string.h>
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "display_details.h"
#include "display_keyboard.h"
#include "display_main_top.h"
#include "display_widgets.h"
#include "display_ws349.h"
#include "fonts/ui_fonts.h"

#define DEFAULT_TEXT    "Preset Description..."
#define KEYBOARD_HEIGHT 275
#define EDIT_HEIGHT     56
#define EDIT_PADDING    16
#define MAX_LINES       2
#define NAME_GAP        10

static char saved_text[MAX_PRESET_USER_TEXT_LENGTH];
static uint32_t shown_preset;
static lv_obj_t* note_label;
static lv_area_t note_area;
static lv_coord_t note_height = 0;

static bool is_note(const char* text)
{
    return (text[0] != 0) && (strcmp(text, DEFAULT_TEXT) != 0);
}

const char* display_details_get_text(void)
{
    const char* text = lv_textarea_get_text(objects.ui_preset_details_text_area);

    return is_note(text) ? text : "";
}

static void end_editing(void)
{
    lv_obj_add_flag(objects.ui_entry_keyboard, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_state(objects.ui_preset_details_text_area, LV_STATE_DISABLED);
}

static void keyboard_cancelled(lv_event_t* e)
{
    end_editing();
    lv_textarea_set_text(objects.ui_preset_details_text_area, saved_text);
}

// The note is written in a line above the keyboard. The note itself is a label, as that can end with dots
static void arrange_editor(void)
{
    lv_obj_t* text = objects.ui_preset_details_text_area;
    lv_coord_t top = LV_VER_RES - KEYBOARD_HEIGHT;

    lv_obj_set_pos(objects.ui_entry_keyboard, 0, top);
    lv_obj_set_size(objects.ui_entry_keyboard, LV_HOR_RES, KEYBOARD_HEIGHT);
    lv_obj_add_event_cb(objects.ui_entry_keyboard, keyboard_cancelled, LV_EVENT_CANCEL, NULL);
    display_keyboard_init(objects.ui_entry_keyboard, MAX_PRESET_USER_TEXT_LENGTH - 1);

    lv_textarea_set_one_line(text, true);
    lv_textarea_set_max_length(text, MAX_PRESET_USER_TEXT_LENGTH - 1);
    lv_obj_set_pos(text, 0, top - EDIT_HEIGHT);
    lv_obj_set_size(text, LV_HOR_RES, EDIT_HEIGHT);
    lv_obj_set_style_radius(text, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(text, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(text, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(text, lv_color_hex(COLOR_BUTTON), LV_PART_MAIN);
    lv_obj_set_style_pad_hor(text, EDIT_PADDING, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(text, (EDIT_HEIGHT - ui_font_korean_20.line_height) / 2, LV_PART_MAIN);
    display_main_style_text(text, &ui_font_korean_20, COLOR_TEXT);
#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        lv_obj_t* keyboard = objects.ui_entry_keyboard;
        lv_obj_set_pos(keyboard, 0, strip_y(36));
        lv_obj_set_height(keyboard, LV_VER_RES - strip_y(36));
        lv_obj_set_style_text_font(keyboard, &strip_small, LV_PART_ITEMS);
        lv_obj_set_style_pad_all(keyboard, 4, 0);
        lv_obj_set_style_pad_gap(keyboard, 5, 0);
        lv_obj_set_pos(text, 0, 0);
        lv_obj_set_height(text, strip_y(36));
        lv_obj_set_style_pad_ver(text, (strip_y(36) - strip_small.line_height)/2, 0);
        display_main_style_text(text, &strip_small, COLOR_TEXT);
    }
#endif
    lv_obj_add_flag(text, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(text);
}

void display_details_init(const lv_area_t* area)
{
    arrange_editor();

    note_label = lv_label_create(lv_obj_get_parent(objects.ui_preset_details_text_area));
    lv_label_set_long_mode(note_label, LV_LABEL_LONG_DOT);
    lv_label_set_text(note_label, "");
    note_area = *area;
    display_main_style_text(note_label, &ui_font_korean_20, COLOR_SOFT);
#ifdef HAS_WS349_UI
    if (ws349_active()) lv_obj_set_style_text_font(note_label, &strip_small, 0);
#endif
    lv_obj_add_flag(note_label, LV_OBJ_FLAG_HIDDEN);
}

lv_coord_t display_details_get_height(void)
{
    return note_height;
}

bool display_details_is_writing(void)
{
    return !lv_obj_has_state(objects.ui_preset_details_text_area, LV_STATE_DISABLED) && (control_get_current_preset_index() == shown_preset);
}

static void show_note(void)
{
    lv_coord_t width = lv_area_get_width(&note_area);
    lv_point_t size;

    const lv_font_t* font = lv_obj_get_style_text_font(note_label, 0);
    lv_txt_get_size(&size, saved_text, font, 0, 0, width, LV_TEXT_FLAG_NONE);
    lv_coord_t height = LV_MIN(size.y, MAX_LINES * font->line_height);
    height = LV_MIN(height, lv_area_get_height(&note_area));
    lv_obj_set_pos(note_label, note_area.x1, note_area.y2 + 1 - height);
    lv_obj_set_size(note_label, width, height);
    lv_label_set_text(note_label, saved_text);
}

void display_details_refresh(void)
{
    lv_obj_t* editor = objects.ui_preset_details_text_area;
    const char* text = lv_textarea_get_text(editor);
    uint32_t preset = control_get_current_preset_index();
    bool is_editing = !lv_obj_has_state(editor, LV_STATE_DISABLED);

    if (is_editing && (preset != shown_preset))
    {
        // the controller shows the text of the new preset
        end_editing();
        is_editing = false;
    }
    if (!is_editing)
    {
        display_keyboard_reset(objects.ui_entry_keyboard);
    }
    if (!is_editing && (strcmp(saved_text, text) != 0))
    {
        snprintf(saved_text, sizeof(saved_text), "%s", text);
        show_note();
    }
    shown_preset = preset;

    bool has_note = is_note(text);
    display_set_hidden(editor, !is_editing);
    display_set_hidden(note_label, is_editing || !has_note);

    // the name also makes room for the line that is written in
    note_height = is_editing ? EDIT_HEIGHT : (has_note ? lv_obj_get_style_height(note_label, LV_PART_MAIN) + NAME_GAP : 0);
}
