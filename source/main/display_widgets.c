/*
 Shared parts of the runtime built screens
*/

#include "sdkconfig.h"


#include <string.h>
#include "lvgl.h"
#include "display_korean.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "fonts/ui_fonts.h"

#define TITLE_MARK_WIDTH        4
#define TITLE_GAP               12
#define HEADER_HELP_WIDTH       64

lv_obj_t* display_create_label(lv_obj_t* parent, const char* text, uint32_t color)
{
    lv_obj_t* label = lv_label_create(parent);
    lv_label_set_text(label, ui_text(text));
    lv_obj_set_style_text_font(label, &ui_font_korean_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);

    return label;
}

lv_obj_t* display_create_button(lv_obj_t* parent, const char* text, lv_coord_t width, lv_coord_t height, lv_event_cb_t callback)
{
    lv_obj_t* button = lv_btn_create(parent);
    lv_obj_set_size(button, width, height);
    lv_obj_set_style_bg_color(button, lv_color_hex(COLOR_BUTTON), LV_PART_MAIN);
    lv_obj_set_style_bg_color(button, lv_color_hex(COLOR_DARK_PANEL), LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_radius(button, CORNER_RADIUS, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(button, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(button, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(button, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
    lv_obj_set_style_pad_all(button, 0, LV_PART_MAIN);
    // the content is centered, so it moves by half of it
    lv_obj_set_style_pad_top(button, 2 * PRESS_DEPTH, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, NULL);

    lv_obj_t* label = display_create_label(button, text, COLOR_TEXT);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(label);

    return button;
}

lv_obj_t* display_create_box(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t width, lv_coord_t height)
{
    lv_obj_t* box = lv_obj_create(parent);

    lv_obj_remove_style_all(box);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(box, width, height);
    lv_obj_align(box, LV_ALIGN_TOP_LEFT, x, y);
    return box;
}

void display_set_text(lv_obj_t* label, const char* text)
{
    if (strcmp(lv_label_get_text(label), text) != 0)
    {
        lv_label_set_text(label, text);
    }
}

void display_set_hidden(lv_obj_t* obj, bool is_hidden)
{
    if (is_hidden == lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN))
    {
        return;
    }
    if (is_hidden)
    {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

void display_style_sunken(lv_obj_t* obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(obj, lv_color_hex(COLOR_DARK_PANEL), LV_PART_MAIN);
    lv_obj_set_style_radius(obj, CORNER_RADIUS, LV_PART_MAIN);
}

void display_style_title(lv_obj_t* label)
{
    lv_obj_set_style_border_width(label, TITLE_MARK_WIDTH, LV_PART_MAIN);
    lv_obj_set_style_border_side(label, LV_BORDER_SIDE_LEFT, LV_PART_MAIN);
    lv_obj_set_style_border_color(label, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_set_style_pad_left(label, TITLE_GAP, LV_PART_MAIN);

    // LVGL makes room for the border on all sides
    lv_obj_set_style_pad_ver(label, -TITLE_MARK_WIDTH, LV_PART_MAIN);
}

void display_style_glow(lv_obj_t* obj, bool is_lit)
{
    lv_obj_set_style_shadow_color(obj, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_set_style_shadow_opa(obj, GLOW_OPACITY, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(obj, is_lit ? GLOW_WIDTH : 0, LV_PART_MAIN);
}

lv_obj_t* display_create_overlay(lv_obj_t* parent)
{
    lv_obj_t* overlay = lv_obj_create(parent);
    lv_obj_set_size(overlay, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(overlay, lv_color_hex(COLOR_BACKGROUND), LV_PART_MAIN);
    lv_obj_set_style_border_width(overlay, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(overlay, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(overlay, SCREEN_MARGIN, LV_PART_MAIN);
    lv_obj_clear_flag(overlay, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_GESTURE_BUBBLE);

    return overlay;
}

lv_obj_t* display_create_header_button(lv_obj_t* overlay, const char* icon, const char* text, lv_coord_t right, lv_coord_t width, lv_event_cb_t callback)
{
    lv_obj_t* tool = display_create_tool(overlay, icon, text, LV_HOR_RES - right - width, width, HEADER_HEIGHT - 1, callback);

    display_tool_add_line(tool);
    return tool;
}

lv_obj_t* display_create_help_button(lv_obj_t* overlay, lv_coord_t right, lv_event_cb_t callback)
{
    return display_create_header_button(overlay, "", "?", right, HEADER_HELP_WIDTH, callback);
}

lv_obj_t* display_create_header(lv_obj_t* overlay, const char* title, lv_event_cb_t close_callback)
{
    lv_obj_set_style_pad_all(overlay, 0, LV_PART_MAIN);
    display_create_bar(overlay, 0, HEADER_HEIGHT, true);

    lv_obj_t* label = display_create_label(overlay, title, COLOR_TEXT);
    display_style_title(label);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, SCREEN_MARGIN, (HEADER_HEIGHT - ui_font_korean_24.line_height) / 2);
    return display_create_header_button(overlay, LV_SYMBOL_CLOSE, "Close", 0, HEADER_CLOSE_WIDTH, close_callback);
}

void display_style_lit(lv_obj_t* button, bool is_lit)
{
    lv_obj_set_style_bg_color(button, lv_color_hex(is_lit ? COLOR_ACCENT : COLOR_BUTTON), LV_PART_MAIN);
    lv_obj_set_style_text_color(lv_obj_get_child(button, 0), lv_color_hex(is_lit ? COLOR_ON_LIGHT : COLOR_TEXT), LV_PART_MAIN);
    lv_obj_set_style_border_color(button, lv_color_hex(is_lit ? COLOR_ACCENT : COLOR_EDGE), LV_PART_MAIN);
}

void display_fit_text(lv_obj_t* label, const char* text, const lv_font_t* const* fonts, uint32_t count, lv_coord_t width, lv_coord_t height)
{
    lv_point_t size = {0, 0};
    uint32_t index = 0;

    for (; index < count; index++)
    {
        lv_txt_get_size(&size, text, fonts[index], 0, 0, width, LV_TEXT_FLAG_NONE);
        if (size.y <= height)
        {
            break;
        }
    }
    if (index == count)
    {
        index = count - 1;
        size.y = height / fonts[index]->line_height * fonts[index]->line_height;
    }
    lv_obj_set_style_text_font(label, fonts[index], LV_PART_MAIN);
    lv_obj_set_size(label, width, size.y);
    lv_label_set_text(label, text);
}
