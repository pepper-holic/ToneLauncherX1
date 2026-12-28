#include "sdkconfig.h"


#include <stdbool.h>
#include "lvgl.h"
#include "display_graph_tag.h"
#include "display_widgets.h"
#include "fonts/ui_fonts.h"

#define DOT_RADIUS              15
#define GAP                     5
#define PADDING_X               5
#define PADDING_Y               1
#define EDGE                    3
#define SIDES                   4

static lv_obj_t* create_label(lv_obj_t* graph, uint32_t color)
{
    lv_obj_t* label = lv_label_create(graph);

    lv_obj_set_style_text_font(label, &ui_font_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_color(label, lv_color_hex(COLOR_DARK_PANEL), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(label, LV_OPA_90, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(label, PADDING_X, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(label, PADDING_Y, LV_PART_MAIN);
    return label;
}

// above, below, right, left. Moved sideways or up and down to stay inside
static lv_area_t get_place(const lv_obj_t* graph, const lv_obj_t* label, lv_point_t dot, uint32_t side)
{
    lv_coord_t width = lv_obj_get_width(label);
    lv_coord_t height = lv_obj_get_height(label);
    const lv_point_t places[SIDES] =
    {
        {dot.x - width / 2, dot.y - DOT_RADIUS - GAP - height},
        {dot.x - width / 2, dot.y + DOT_RADIUS + GAP},
        {dot.x + DOT_RADIUS + GAP, dot.y - height / 2},
        {dot.x - DOT_RADIUS - GAP - width, dot.y - height / 2},
    };
    lv_coord_t x = LV_CLAMP(EDGE, places[side].x, lv_obj_get_width(graph) - EDGE - width);
    lv_coord_t y = LV_CLAMP(EDGE, places[side].y, lv_obj_get_height(graph) - EDGE - height);

    return (lv_area_t){x, y, x + width - 1, y + height - 1};
}

static bool is_touching(const lv_area_t* first, const lv_area_t* second)
{
    return (first->x1 <= second->x2) && (second->x1 <= first->x2) && (first->y1 <= second->y2) && (second->y1 <= first->y2);
}

static bool is_free(const lv_area_t* place, const lv_area_t* taken, uint32_t taken_count, const lv_point_t* dots, uint32_t dot_count)
{
    for (uint32_t index = 0; index < taken_count; index++)
    {
        if (is_touching(place, &taken[index]))
        {
            return false;
        }
    }
    for (uint32_t index = 0; index < dot_count; index++)
    {
        lv_area_t dot = {dots[index].x - DOT_RADIUS, dots[index].y - DOT_RADIUS, dots[index].x + DOT_RADIUS, dots[index].y + DOT_RADIUS};
        if (is_touching(place, &dot))
        {
            return false;
        }
    }
    return true;
}

void display_graph_tags_show(tGraphTags* tags, lv_obj_t* graph, uint32_t count, const lv_point_t* dots, const uint32_t* colors,
    char texts[][GRAPH_TAG_LENGTH])
{
    lv_area_t taken[GRAPH_TAG_MAX];

    count = LV_MIN(count, GRAPH_TAG_MAX);
    for (uint32_t index = 0; index < count; index++)
    {
        if (tags->labels[index] == NULL)
        {
            tags->labels[index] = create_label(graph, colors[index]);
        }
        display_set_text(tags->labels[index], texts[index]);
    }
    lv_obj_update_layout(graph);

    for (uint32_t index = 0; index < count; index++)
    {
        taken[index] = get_place(graph, tags->labels[index], dots[index], 0);
        for (uint32_t side = 0; side < SIDES; side++)
        {
            lv_area_t place = get_place(graph, tags->labels[index], dots[index], side);
            if (is_free(&place, taken, index, dots, count))
            {
                taken[index] = place;
                break;
            }
        }
        lv_obj_set_pos(tags->labels[index], taken[index].x1, taken[index].y1);
    }
}
