#include "sdkconfig.h"


#include <string.h>
#include "lvgl.h"
#include "display_keyboard.h"
#include "display_text_editor.h"
#include "display_widgets.h"

#define KEYBOARD_HEIGHT     275
#define LINE_HEIGHT         56
#define PADDING             16
#define TITLE_TOP           48

static void (*done_callback)(const char* text);

static void close_editor(lv_obj_t* keyboard)
{
    // async, as this is called from an event of the keyboard
    lv_obj_del_async(lv_obj_get_parent(keyboard));
}

static void cancelled(lv_event_t* e)
{
    close_editor(lv_event_get_target(e));
}

static void done(lv_event_t* e)
{
    lv_obj_t* keyboard = lv_event_get_target(e);
    lv_obj_t* line = lv_keyboard_get_textarea(keyboard);
    const char* text = lv_textarea_get_text(line);

    text += strspn(text, " ");
    size_t length = strlen(text);
    while ((length > 0) && (text[length - 1] == ' '))
    {
        length--;
    }
    char* trimmed = lv_mem_alloc(length + 1);
    if (trimmed != NULL)
    {
        memcpy(trimmed, text, length);
        trimmed[length] = 0;
        done_callback(trimmed);
        lv_mem_free(trimmed);
    }
    close_editor(keyboard);
}

static lv_obj_t* create_line(lv_obj_t* cover, const char* text, size_t max_bytes)
{
    lv_obj_t* line = lv_textarea_create(cover);

    lv_textarea_set_one_line(line, true);
    lv_textarea_set_max_length(line, max_bytes);
    lv_textarea_set_text(line, text);
    lv_obj_set_pos(line, 0, LV_VER_RES - KEYBOARD_HEIGHT - LINE_HEIGHT);
    lv_obj_set_size(line, LV_HOR_RES, LINE_HEIGHT);
    lv_obj_set_style_radius(line, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(line, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(line, lv_color_hex(COLOR_BUTTON), LV_PART_MAIN);
    lv_obj_set_style_pad_hor(line, PADDING, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(line, (LINE_HEIGHT - ui_font_korean_20.line_height) / 2, LV_PART_MAIN);
    lv_obj_set_style_text_font(line, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(line, lv_color_hex(COLOR_TEXT), LV_PART_MAIN);
    lv_obj_add_state(line, LV_STATE_FOCUSED);       // shows the cursor
    return line;
}

void display_text_editor_open(lv_obj_t* parent, const char* title, const char* text, size_t max_bytes, void (*on_done)(const char* text))
{
    lv_obj_t* cover = display_create_box(parent, 0, 0, LV_HOR_RES, LV_VER_RES);

    done_callback = on_done;
    lv_obj_add_flag(cover, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(cover, lv_color_hex(COLOR_BACKGROUND), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(cover, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t* heading = display_create_label(cover, title, COLOR_TEXT);
    display_style_title(heading);
    lv_obj_set_pos(heading, PADDING, TITLE_TOP);

    lv_obj_t* line = create_line(cover, text, max_bytes);
    lv_obj_t* keyboard = lv_keyboard_create(cover);
    lv_obj_set_size(keyboard, LV_HOR_RES, KEYBOARD_HEIGHT);
    lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(keyboard, line);
    lv_obj_add_event_cb(keyboard, cancelled, LV_EVENT_CANCEL, NULL);
    lv_obj_add_event_cb(keyboard, done, LV_EVENT_READY, NULL);
    display_keyboard_init(keyboard, max_bytes);
}
