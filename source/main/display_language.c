#include "sdkconfig.h"


#include "lvgl.h"
#include "control.h"
#include "display_dialog.h"
#include "display_language.h"
#include "display_widgets.h"
#include "display_ws349.h"
#include "ui_language.h"

#define LANGUAGE_BUTTON_HEIGHT  96

// in both languages, as nobody can read the other one
static void language_clicked(lv_event_t* e)
{
    display_dialog_close();
    control_request_language((tLanguage)(uintptr_t)lv_event_get_user_data(e));
}

#ifdef HAS_WS349_UI
#include "display_korean.h"

static void strip_clicked(lv_event_t* e)
{
    lv_indev_t* input = lv_indev_get_act();
    if (input && lv_indev_get_type(input) == LV_INDEV_TYPE_POINTER)
    {
        lv_point_t point;
        lv_indev_get_point(input, &point);
        if (!lv_obj_hit_test(lv_event_get_target(e), &point)) return;
    }
    if (lv_event_get_user_data(e)) language_clicked(e);
    else display_dialog_close();
}

static void strip_button(lv_obj_t* card, int x, int y, int w, int h, const char* text, tLanguage lang)
{
    bool close = lang == LANGUAGE_NONE;
    bool selected = !close && lang == ui_language_get();
    lv_obj_t* button = display_create_button(card, text, strip_x(w), strip_y(h), display_dialog_close_clicked);
    lv_obj_remove_event_cb(button, display_dialog_close_clicked);
    lv_obj_add_event_cb(button, strip_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)lang);
    lv_obj_add_flag(button, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_pos(button, strip_x(x), strip_y(y));
    lv_obj_set_style_radius(button, 10, 0);
    lv_obj_set_style_border_width(button, selected ? 3 : 0, 0);
    lv_obj_set_style_border_color(button, lv_color_hex(COLOR_ACCENT), 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(selected ? 0x15392E : close ? 0x1D2125 : 0x292E32), 0);
    lv_obj_t* label = lv_obj_get_child(button, 0);
    lv_obj_set_style_text_font(label, close ? &strip_small : &strip_large, 0);
    if (selected)
    {
        lv_label_set_text_fmt(label, LV_SYMBOL_OK " %s", text);
        lv_obj_set_style_text_color(label, lv_color_hex(COLOR_ACCENT), 0);
    }
    if (close)
    {
        lv_label_set_text_fmt(label, LV_SYMBOL_CLOSE "  %s", ui_text("Close"));
        lv_obj_set_style_text_color(label, lv_color_hex(COLOR_SOFT), 0);
    }
}

static void strip_language(lv_obj_t* card)
{
    lv_obj_set_layout(card, 0);  // Absolute positions instead of the dialog column.
    lv_obj_set_size(card, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x0D0F10), 0);
    lv_obj_t* title = display_create_label(card, "언어  /  Language", COLOR_TEXT);
    display_style_title(title);
    lv_obj_set_style_text_font(title, &strip_small, 0);
    lv_obj_set_pos(title, strip_x(20), strip_y(25));
    if (ui_language_get() != LANGUAGE_NONE)
        strip_button(card, 520, 12, 108, 48, "Close", LANGUAGE_NONE);
    strip_button(card, 12, 64, 304, 96, "한국어", LANGUAGE_KOREAN);
    strip_button(card, 324, 64, 304, 96, "English", LANGUAGE_ENGLISH);
}
#endif

static void create_choice(lv_obj_t* row, const char* text, tLanguage language, lv_coord_t x)
{
    lv_obj_t* button = display_create_button(row, text, DIALOG_WIDTH / 2, LANGUAGE_BUTTON_HEIGHT, display_dialog_close_clicked);

    lv_obj_remove_event_cb(button, display_dialog_close_clicked);
    lv_obj_add_event_cb(button, language_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)language);
    lv_obj_set_pos(button, x, 0);
    display_style_lit(button, ui_language_get() == language);
}

void display_language_open(void)
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        strip_language(card);
        return;
    }
#endif

    lv_obj_t* column = display_create_box(card, 0, 0, DIALOG_WIDTH, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(column, DIALOG_PADDING, LV_PART_MAIN);
    display_style_title(display_create_label(column, "언어 / Language", COLOR_TEXT));

    lv_obj_t* row = display_create_box(card, 0, 0, DIALOG_WIDTH, LANGUAGE_BUTTON_HEIGHT);
    create_choice(row, "한국어", LANGUAGE_KOREAN, 0);
    create_choice(row, "English", LANGUAGE_ENGLISH, DIALOG_WIDTH / 2);

    if (ui_language_get() != LANGUAGE_NONE)
    {
        display_dialog_style_quiet(display_create_button(card, "Close", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
    }
}
