#include "sdkconfig.h"


#include "lvgl.h"
#include "display_korean.h"
#include "display_stage.h"
#include "display_tool.h"
#include "display_widgets.h"

#define LINE_MARGIN             4           // part of the height that stays free above and below a line
#define LIT_LINE_WIDTH          3
#define ICON_GAP                8

lv_obj_t* display_create_bar(lv_obj_t* parent, lv_coord_t y, lv_coord_t height, bool is_below)
{
    lv_obj_t* bar = display_create_box(parent, 0, y, LV_HOR_RES, height);

    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(COLOR_CHAIN), LV_PART_MAIN);
    lv_obj_t* line = display_create_box(bar, 0, is_below ? height - 1 : 0, LV_HOR_RES, 1);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(line, lv_color_hex(COLOR_LINE), LV_PART_MAIN);
    return bar;
}

void display_style_flat(lv_obj_t* button)
{
    lv_obj_set_style_bg_opa(button, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(button, LV_OPA_20, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(button, lv_color_hex(COLOR_TEXT), LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_border_width(button, 0, LV_PART_MAIN);
}

void display_tool_set_text(lv_obj_t* tool, const char* icon, const char* text)
{
    lv_label_set_text_fmt(lv_obj_get_child(tool, 0), "%s%s%s", icon, (icon[0] != 0) ? "  " : "", ui_text(text));
}

void display_tool_light_icon(lv_obj_t* tool, const char* icon, const char* text)
{
    lv_obj_t* label = lv_obj_get_child(tool, 0);

    lv_label_set_recolor(label, true);
    lv_label_set_text_fmt(label, "#%06X %s#  %s", COLOR_ACCENT, icon, ui_text(text));
}

lv_obj_t* display_create_tool(lv_obj_t* parent, const char* icon, const char* text, lv_coord_t x, lv_coord_t width, lv_coord_t height,
    lv_event_cb_t callback)
{
    lv_obj_t* tool = display_create_button(parent, text, width, height, callback);

    display_style_flat(tool);
    lv_obj_set_pos(tool, x, 0);
    lv_obj_set_style_text_font(lv_obj_get_child(tool, 0), &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(lv_obj_get_child(tool, 0), lv_color_hex(COLOR_SOFT), LV_PART_MAIN);
    display_tool_set_text(tool, icon, text);
    return tool;
}

lv_obj_t* display_create_icon_tool(lv_obj_t* parent, const char* icon, const char* text, lv_coord_t x, lv_coord_t width, lv_coord_t height,
    lv_event_cb_t callback)
{
    lv_obj_t* tool = display_create_button(parent, text, width, height, callback);
    lv_obj_t* picture = lv_label_create(tool);

    display_style_flat(tool);
    lv_obj_set_pos(tool, x, 0);
    lv_obj_set_flex_flow(tool, LV_FLEX_FLOW_COLUMN_REVERSE);
    lv_obj_set_flex_align(tool, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(tool, ICON_GAP, LV_PART_MAIN);

    lv_label_set_text(picture, icon);
    lv_obj_set_style_text_font(picture, &ui_font_34, LV_PART_MAIN);
    lv_obj_set_style_text_color(picture, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    return tool;
}

void display_tool_add_line(lv_obj_t* tool)
{
    lv_coord_t height = lv_obj_get_style_height(tool, LV_PART_MAIN);
    lv_obj_t* line = display_create_box(tool, 0, height / LINE_MARGIN, 1, height - 2 * (height / LINE_MARGIN));

    // held from below, as the padding above grows while the tool is touched
    lv_obj_align(line, LV_ALIGN_BOTTOM_LEFT, 0, -(height / LINE_MARGIN));
    lv_obj_add_flag(line, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(line, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
}

void display_tool_set_lit(lv_obj_t* tool, bool is_lit)
{
    lv_obj_set_style_text_color(lv_obj_get_child(tool, 0), lv_color_hex(is_lit ? COLOR_ACCENT : COLOR_SOFT), LV_PART_MAIN);
    lv_obj_set_style_border_width(tool, is_lit ? LIT_LINE_WIDTH : 0, LV_PART_MAIN);
    lv_obj_set_style_border_side(tool, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(tool, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
}
