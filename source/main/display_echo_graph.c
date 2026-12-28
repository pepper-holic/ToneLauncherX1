#include "sdkconfig.h"


#include <math.h>
#include "lvgl.h"
#include "display_echo_graph.h"
#include "display_value_box.h"
#include "display_widgets.h"

#define MIN_RANGE               2000        // msec
#define MIN_STEP                10          // msec, nearer echos can't be told apart
#define FULL                    100         // percent
#define GRID_PARTS              4
#define LAST_REVERB_MARK        500         // msec. The length of the tail isn't known, so it gets no numbers
#define REVERB_GRID             250
#define TAIL_DECAY              4.0f        // it is nearly silent at the end
#define COLOR_GRID              0x303030
#define COLOR_TAIL              0x5C6B64

typedef struct
{
    lv_coord_t left;
    lv_coord_t right;
    lv_coord_t top;
    lv_coord_t bottom;
    lv_coord_t base;            // silence
    lv_coord_t height;          // of 100 percent
} tPlot;

static tPlot get_plot(const tEchoGraph* graph)
{
    tPlot plot =
    {
        .left = graph->is_large ? 60 : 6,
        .right = lv_obj_get_width(graph->obj) - (graph->is_large ? 20 : 4),
        .top = graph->is_large ? 48 : 5,
        .bottom = lv_obj_get_height(graph->obj) - (graph->is_large ? 34 : 5),
    };

    plot.base = graph->shape.is_ping_pong ? (plot.top + plot.bottom) / 2 : plot.bottom;
    plot.height = plot.base - plot.top;
    return plot;
}

static lv_coord_t get_x(const tEchoGraph* graph, const tPlot* plot, int32_t time)
{
    return plot->left + time * (plot->right - plot->left) / graph->range;
}

static lv_coord_t get_y(const tPlot* plot, float level)
{
    return plot->base - lroundf(level * plot->height / FULL);
}

static void calculate(tEchoGraph* graph)
{
    const tEchoShape* shape = &graph->shape;

    graph->range = MIN_RANGE;
    while (!shape->is_reverb && (2 * shape->start > graph->range))
    {
        graph->range *= 2;
    }

    tPlot plot = get_plot(graph);
    graph->dots[0] = (lv_point_t){get_x(graph, &plot, shape->start), get_y(&plot, shape->mix)};
    if (shape->is_reverb)
    {
        graph->dots[1] = (lv_point_t){get_x(graph, &plot, shape->start + shape->tail), plot.base};
    }
    else
    {
        float level = (float)shape->mix * shape->feedback / FULL;
        graph->dots[1] = (lv_point_t){get_x(graph, &plot, 2 * shape->start), get_y(&plot, shape->is_ping_pong ? -level : level)};
    }
}

static void draw_mark(lv_draw_ctx_t* draw, const lv_obj_t* obj, lv_coord_t x, lv_coord_t y, int32_t value, const char* unit)
{
    lv_draw_label_dsc_t label;
    lv_area_t area = {obj->coords.x1 + x, obj->coords.y1 + y, obj->coords.x1 + x + 80, obj->coords.y1 + y + 20};
    char text[16];

    lv_snprintf(text, sizeof(text), "%d%s", (int)value, unit);
    lv_draw_label_dsc_init(&label);
    label.font = &ui_font_16;
    label.color = lv_color_hex(COLOR_MUTED);
    lv_draw_label(draw, &label, &area, text, NULL);
}

static void draw_grid(lv_draw_ctx_t* draw, const tEchoGraph* graph, const tPlot* plot)
{
    int32_t step = graph->shape.is_reverb ? REVERB_GRID : graph->range / GRID_PARTS;
    int32_t last = graph->shape.is_reverb ? LAST_REVERB_MARK : graph->range;
    lv_draw_line_dsc_t line;

    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(COLOR_GRID);
    line.width = 1;
    for (int32_t time = 0; time <= last; time += step)
    {
        lv_coord_t x = get_x(graph, plot, time);
        display_graph_draw_line(draw, graph->obj, (lv_point_t){x, plot->top}, (lv_point_t){x, plot->bottom}, &line);
        if (graph->is_large && (time < graph->range))
        {
            draw_mark(draw, graph->obj, x + 4, plot->bottom + 10, time, " ms");
        }
    }

    for (int32_t level = 0; level <= FULL; level += FULL / 2)
    {
        lv_coord_t y = get_y(plot, level);
        line.color = lv_color_hex((level == 0) ? COLOR_MUTED : COLOR_GRID);
        display_graph_draw_line(draw, graph->obj, (lv_point_t){plot->left, y}, (lv_point_t){plot->right, y}, &line);
        if (graph->is_large)
        {
            draw_mark(draw, graph->obj, 8, y - 8, level, "%");
        }
    }
}

static void draw_bar(lv_draw_ctx_t* draw, const tEchoGraph* graph, const tPlot* plot, int32_t time, float level, uint32_t color)
{
    lv_coord_t x = get_x(graph, plot, time);
    lv_draw_line_dsc_t line;

    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(color);
    line.width = graph->is_large ? 8 : 3;
    display_graph_draw_line(draw, graph->obj, (lv_point_t){x, plot->base}, (lv_point_t){x, get_y(plot, level)}, &line);
}

static void draw_echos(lv_draw_ctx_t* draw, const tEchoGraph* graph, const tPlot* plot)
{
    int32_t step = LV_MAX(graph->shape.start, MIN_STEP);
    float level = graph->shape.mix;
    bool is_down = false;

    for (int32_t time = graph->shape.start; (time <= graph->range) && (level * plot->height >= FULL); time += step)
    {
        draw_bar(draw, graph, plot, time, is_down ? -level : level, COLOR_CREAM);
        level = level * graph->shape.feedback / FULL;
        is_down = graph->shape.is_ping_pong && !is_down;
    }
}

static void draw_tail(lv_draw_ctx_t* draw, const tEchoGraph* graph, const tPlot* plot)
{
    lv_coord_t from = get_x(graph, plot, graph->shape.start);
    lv_coord_t to = get_x(graph, plot, graph->shape.start + graph->shape.tail);
    lv_coord_t step = graph->is_large ? 8 : 4;
    lv_point_t last = {from, get_y(plot, graph->shape.mix)};
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_t outline;

    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(COLOR_TAIL);
    line.width = 2;
    outline = line;
    outline.color = lv_color_hex(COLOR_CREAM);
    outline.width = graph->is_large ? 4 : 2;
    outline.round_start = 1;
    outline.round_end = 1;
    display_graph_draw_line(draw, graph->obj, (lv_point_t){from, plot->base}, last, &outline);
    for (lv_coord_t x = from + step; x <= to; x += step)
    {
        lv_point_t next = {x, get_y(plot, graph->shape.mix * expf(-TAIL_DECAY * (x - from) / (to - from)))};
        display_graph_draw_line(draw, graph->obj, (lv_point_t){x, plot->base}, next, &line);
        display_graph_draw_line(draw, graph->obj, last, next, &outline);
        last = next;
    }
}

static void draw_graph(lv_event_t* e)
{
    lv_draw_ctx_t* draw = lv_event_get_draw_ctx(e);
    const tEchoGraph* graph = lv_event_get_user_data(e);

    if (graph->range == 0)
    {
        return;
    }

    tPlot plot = get_plot(graph);
    draw_grid(draw, graph, &plot);
    // the note itself
    draw_bar(draw, graph, &plot, 0, FULL, COLOR_MUTED);
    (graph->shape.is_reverb ? draw_tail : draw_echos)(draw, graph, &plot);
    if (graph->is_large)
    {
        display_graph_draw_dot(draw, graph->obj, graph->dots[1], COLOR_SECOND, 15);
        display_graph_draw_dot(draw, graph->obj, graph->dots[0], COLOR_ACCENT, 15);
    }
}

void display_echo_graph_create(tEchoGraph* graph, lv_obj_t* parent, const lv_area_t* area, bool is_large)
{
    graph->is_large = is_large;
    graph->obj = display_create_box(parent, area->x1, area->y1, lv_area_get_width(area), lv_area_get_height(area));
    display_style_sunken(graph->obj);
    lv_obj_add_flag(graph->obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(graph->obj, draw_graph, LV_EVENT_DRAW_MAIN_END, graph);
}

void display_echo_graph_show(tEchoGraph* graph, const tEchoShape* shape)
{
    const tEchoShape* old = &graph->shape;

    if ((graph->range != 0) && (old->is_reverb == shape->is_reverb) && (old->is_ping_pong == shape->is_ping_pong) && (old->start == shape->start)
        && (old->mix == shape->mix) && (old->feedback == shape->feedback) && (old->tail == shape->tail))
    {
        return;
    }

    graph->shape = *shape;
    lv_obj_update_layout(graph->obj);
    calculate(graph);
    lv_obj_invalidate(graph->obj);
}

float display_echo_graph_get_time_step(const tEchoGraph* graph)
{
    tPlot plot = get_plot(graph);
    return (float)graph->range / (plot.right - plot.left);
}

float display_echo_graph_get_level_step(const tEchoGraph* graph)
{
    return (float)FULL / get_plot(graph).height;
}
