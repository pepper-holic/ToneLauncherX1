#include "sdkconfig.h"


#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "display_knob_zoom.h"
#include "display_korean.h"
#include "display_tool.h"
#include "display_value_box.h"
#include "display_widgets.h"
#include "fonts/ui_fonts.h"

#define BOX_GAP                 8
#define BOX_PADDING             10
#define DASH_LENGTH             10
#define DASH_STEP               18
#define SMALL_DOT               5
#define HINT_TEXT_WIDTH         200         // smaller graphs only get the arrow
#define NOTE_LEFT               76          // right of the numbers

static void box_touched(lv_event_t* e)
{
    // a tap opens it as well
    if (!display_knob_zoom_is_held(e, true) && (lv_event_get_code(e) != LV_EVENT_CLICKED))
    {
        return;
    }

    tValueBox* box = lv_event_get_user_data(e);
    tZoomTarget target = {box->anchor, box->slider, box->slider_label, box->zoom_title, box->finish, true};

    box->dial.min = lv_slider_get_min_value(box->slider);
    box->dial.max = lv_slider_get_max_value(box->slider);
    box->dial.value = lv_slider_get_value(box->slider);
    display_knob_zoom_open(&target);
}

static lv_obj_t* create_text(lv_obj_t* parent, const char* text, const lv_font_t* font, uint32_t color, lv_align_t align, lv_coord_t y)
{
    lv_obj_t* label = display_create_label(parent, text, color);

    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_align(label, align, BOX_PADDING, y);
    return label;
}

void display_value_box_create(tValueBox* box, lv_obj_t* overlay, uint32_t index, uint32_t count)
{
    lv_coord_t width = (LV_HOR_RES - 2 * SCREEN_MARGIN - (count - 1) * BOX_GAP) / count;
    lv_obj_t* obj = display_create_box(overlay, SCREEN_MARGIN + index * (width + BOX_GAP),
        LV_VER_RES - SCREEN_MARGIN - VALUE_BOX_HEIGHT, width, VALUE_BOX_HEIGHT);

    display_style_sunken(obj);
    lv_obj_set_style_bg_color(obj, lv_color_hex(COLOR_BUTTON), LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(obj, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(obj, box_touched, LV_EVENT_ALL, box);

    create_text(obj, box->name, &ui_font_16, box->color, LV_ALIGN_TOP_LEFT, BOX_PADDING - 2);
    box->value = create_text(obj, "", &ui_font_korean_24, COLOR_TEXT, LV_ALIGN_BOTTOM_LEFT, 4 - BOX_PADDING);

    box->dial = (tDial){.divider = box->divider, .type = KNOB_BLACK, .scale_color = COLOR_CREAM};
    box->anchor = display_create_box(obj, (width - VALUE_BOX_HEIGHT) / 2, 0, VALUE_BOX_HEIGHT, VALUE_BOX_HEIGHT);
    lv_obj_set_user_data(box->anchor, &box->dial);
}

lv_obj_t* display_graph_overlay_create(const char* title, lv_event_cb_t close_callback, lv_event_cb_t help_callback)
{
    lv_obj_t* overlay = display_create_overlay(objects.settings);
    lv_obj_t* back = display_create_header(overlay, title, close_callback);

    display_tool_set_text(back, LV_SYMBOL_LEFT, "Knobs");
    display_create_help_button(overlay, HELP_BUTTON_RIGHT, help_callback);
    return overlay;
}

void display_graph_draw_line(lv_draw_ctx_t* draw, const lv_obj_t* graph, lv_point_t from, lv_point_t to, const lv_draw_line_dsc_t* line)
{
    lv_point_t start = {graph->coords.x1 + from.x, graph->coords.y1 + from.y};
    lv_point_t end = {graph->coords.x1 + to.x, graph->coords.y1 + to.y};

    lv_draw_line(draw, line, &start, &end);
}

// LVGL only has them for level and upright lines
void display_graph_draw_dashes(lv_draw_ctx_t* draw, const lv_obj_t* graph, lv_point_t from, lv_point_t to, const lv_draw_line_dsc_t* line)
{
    int32_t width = to.x - from.x;
    int32_t height = to.y - from.y;

    for (int32_t x = 0; x < width; x += DASH_STEP)
    {
        int32_t end = LV_MIN(x + DASH_LENGTH, width);
        display_graph_draw_line(draw, graph, (lv_point_t){from.x + x, from.y + height * x / width},
            (lv_point_t){from.x + end, from.y + height * end / width}, line);
    }
}

void display_graph_draw_dot(lv_draw_ctx_t* draw, const lv_obj_t* graph, lv_point_t center, uint32_t color, lv_coord_t radius)
{
    lv_coord_t x = graph->coords.x1 + center.x;
    lv_coord_t y = graph->coords.y1 + center.y;
    lv_area_t area = {x - radius, y - radius, x + radius, y + radius};
    lv_draw_rect_dsc_t dot;

    lv_draw_rect_dsc_init(&dot);
    dot.radius = LV_RADIUS_CIRCLE;
    dot.border_color = lv_color_hex(COLOR_DARK_PANEL);
    dot.border_width = (radius > SMALL_DOT) ? 3 : 1;
    dot.bg_color = lv_color_hex(color);
    lv_draw_rect(draw, &dot, &area);
}

void display_graph_add_note(lv_obj_t* graph, const char* text)
{
    lv_obj_t* label = display_create_label(graph, text, COLOR_MUTED);

    lv_obj_set_style_text_font(label, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, NOTE_LEFT, 8);
}

void display_graph_add_mark(lv_obj_t* graph, const char* text, lv_align_t align, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t* label = lv_label_create(graph);

    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &ui_font_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
    lv_obj_align(label, align, x, y);
}

void display_graph_add_hint(lv_obj_t* graph)
{
    lv_obj_t* arrow = lv_label_create(graph);

    lv_obj_update_layout(graph);
    if (lv_obj_get_width(graph) >= HINT_TEXT_WIDTH)
    {
        lv_obj_t* label = display_create_label(graph, "Graph", COLOR_MUTED);
        lv_obj_set_style_text_font(label, &ui_font_korean_20, LV_PART_MAIN);
        lv_obj_align(label, LV_ALIGN_BOTTOM_RIGHT, -26, -6);
    }
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_font(arrow, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(arrow, lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
    lv_obj_align(arrow, LV_ALIGN_BOTTOM_RIGHT, -8, -6);
}
