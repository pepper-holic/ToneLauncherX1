#include "sdkconfig.h"


#include <math.h>
#include <stdlib.h>
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "display_dynamics.h"
#include "display_front.h"
#include "display_graph_tag.h"
#include "display_help.h"
#include "display_value_box.h"
#include "display_widgets.h"

#define MAX_CORNERS             4
#define GRID_STEP_DB            20
#define LARGE_HEIGHT            200
#define COLOR_GRID              0x303030
// The manual has no ratio and no knee, so this part of the line is only a guess and drawn with dashes
#define COMP_GUESSED_RATIO      4
#define COMP_GAIN_INPUT         (-50)       // below every threshold, where only the gain changes the level

typedef enum
{
    DOT_THRESHOLD,              // moves sideways
    DOT_LEVEL,                  // moves up and down. Depth of the gate, gain of the compressor
    DOT_COUNT,
    BOX_TIME = DOT_COUNT,
    BOX_COUNT
} tDot;

typedef struct
{
    lv_obj_t* obj;
    int32_t threshold;
    int32_t level;
    lv_point_t corners[MAX_CORNERS];
    uint32_t corner_count;
    lv_point_t dots[DOT_COUNT];
} tGraph;

typedef struct
{
    const char* title;
    tHelpId help;
    tFinish finish;
    int32_t min_input;          // dB, up to 0
    int32_t min_output;
    int32_t max_output;
    const char* names[BOX_COUNT];
    const char* units[BOX_COUNT];
    lv_obj_t** sliders[BOX_COUNT];
    lv_obj_t** labels[BOX_COUNT];
} tConfig;

typedef struct
{
    tGraph small;
    tGraph large;
    lv_obj_t* overlay;
    tGraphTags tags;
    tValueBox boxes[BOX_COUNT];
} tPage;

static const tConfig Configs[DYNAMICS_COUNT] =
{
    [DYNAMICS_GATE] =
    {
        "Gate", HELP_GATE_GRAPH, FINISH_GATE, -100, -140, 10, {"Threshold", "Depth", "Release"}, {"dB", "dB", "ms"},
        {&objects.ui_noise_gate_threshold_slider, &objects.ui_noise_gate_depth_slider, &objects.ui_noise_gate_release_slider},
        {&objects.ui_noise_gate_threshold_value, &objects.ui_noise_gate_depth_value, &objects.ui_noise_gate_release_value}
    },
    [DYNAMICS_COMP] =
    {
        "Comp", HELP_COMP_GRAPH, FINISH_COMP, -60, -90, 12, {"Threshold", "Gain", "Attack"}, {"dB", "dB", "ms"},
        {&objects.ui_compressor_threshold_slider, &objects.ui_compressor_gain_slider, &objects.ui_compressor_attack_slider},
        {&objects.ui_compressor_threshold_value, &objects.ui_compressor_gain_value, &objects.ui_compressor_attack_value}
    },
};

static const lv_area_t SmallArea = {48, 240, 501, 317};
static const lv_area_t LargeArea = {SCREEN_MARGIN, 72, 800 - SCREEN_MARGIN - 1, 387};

static tPage Pages[DYNAMICS_COUNT];
static tDot dragged_dot;
static lv_point_t drag_start;
static int32_t start_value;

static const tConfig* get_config(const tPage* page)
{
    return &Configs[page - Pages];
}

static lv_coord_t get_x(const tConfig* config, const tGraph* graph, int32_t input)
{
    return (input - config->min_input) * (lv_obj_get_width(graph->obj) - 1) / -config->min_input;
}

static lv_coord_t get_y(const tConfig* config, const tGraph* graph, int32_t output)
{
    return (config->max_output - output) * (lv_obj_get_height(graph->obj) - 1) / (config->max_output - config->min_output);
}

static void add_corner(const tConfig* config, tGraph* graph, int32_t input, int32_t output)
{
    graph->corners[graph->corner_count++] = (lv_point_t){get_x(config, graph, input), get_y(config, graph, output)};
}

static lv_coord_t get_dot_radius(const tGraph* graph)
{
    return (lv_obj_get_height(graph->obj) > LARGE_HEIGHT) ? 15 : 5;
}

static void calculate(const tConfig* config, tGraph* graph)
{
    int32_t threshold = graph->threshold;
    int32_t level = graph->level;
    lv_coord_t radius = get_dot_radius(graph);

    graph->corner_count = 0;
    add_corner(config, graph, config->min_input, config->min_input + level);
    add_corner(config, graph, threshold, threshold + level);
    graph->dots[DOT_LEVEL] = graph->corners[1];
    graph->dots[DOT_THRESHOLD] = graph->corners[1];

    if (config->finish == FINISH_GATE)
    {
        // jumps up where it opens
        add_corner(config, graph, threshold, threshold);
        graph->dots[DOT_THRESHOLD] = graph->corners[2];
        add_corner(config, graph, 0, 0);
    }
    else
    {
        add_corner(config, graph, 0, threshold - threshold / COMP_GUESSED_RATIO + level);
        graph->dots[DOT_LEVEL] = (lv_point_t){get_x(config, graph, COMP_GAIN_INPUT), get_y(config, graph, COMP_GAIN_INPUT + level)};
    }

    // the lines may leave the graph, the dots have to stay
    for (uint32_t dot = 0; dot < DOT_COUNT; dot++)
    {
        graph->dots[dot].x = LV_CLAMP(radius, graph->dots[dot].x, lv_obj_get_width(graph->obj) - 1 - radius);
        graph->dots[dot].y = LV_CLAMP(radius, graph->dots[dot].y, lv_obj_get_height(graph->obj) - 1 - radius);
    }
}

static void show_graph(const tPage* page, tGraph* graph)
{
    const tConfig* config = get_config(page);
    int32_t threshold = lv_slider_get_value(*config->sliders[DOT_THRESHOLD]);
    int32_t level = lv_slider_get_value(*config->sliders[DOT_LEVEL]);

    if ((graph->corner_count == 0) || (threshold != graph->threshold) || (level != graph->level))
    {
        graph->threshold = threshold;
        graph->level = level;
        lv_obj_update_layout(graph->obj);
        calculate(config, graph);
        lv_obj_invalidate(graph->obj);
    }
}

static bool is_open(const tPage* page)
{
    return (page->overlay != NULL) && !lv_obj_has_flag(page->overlay, LV_OBJ_FLAG_HIDDEN);
}

static void show_tags(tPage* page)
{
    static const uint32_t Colors[DOT_COUNT] = {COLOR_ACCENT, COLOR_SECOND};
    char texts[DOT_COUNT][GRAPH_TAG_LENGTH];

    lv_snprintf(texts[DOT_THRESHOLD], GRAPH_TAG_LENGTH, "%d dB", (int)page->large.threshold);
    lv_snprintf(texts[DOT_LEVEL], GRAPH_TAG_LENGTH, "%d dB", (int)page->large.level);
    display_graph_tags_show(&page->tags, page->large.obj, DOT_COUNT, page->large.dots, Colors, texts);
}

static void show_page(tPage* page)
{
    const tConfig* config = get_config(page);

    show_graph(page, &page->small);
    if (is_open(page))
    {
        show_graph(page, &page->large);
        show_tags(page);
        for (uint32_t index = 0; index < BOX_COUNT; index++)
        {
            char text[16];
            lv_snprintf(text, sizeof(text), "%d %s", (int)lv_slider_get_value(*config->sliders[index]), config->units[index]);
            display_set_text(page->boxes[index].value, text);
        }
    }
}

static void draw_grid(lv_draw_ctx_t* draw, const tConfig* config, const tGraph* graph)
{
    lv_coord_t right = lv_obj_get_width(graph->obj) - 1;
    lv_coord_t bottom = lv_obj_get_height(graph->obj) - 1;
    lv_draw_line_dsc_t line;

    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(COLOR_GRID);
    line.width = 1;
    for (int32_t level = -GRID_STEP_DB; level > config->min_input; level -= GRID_STEP_DB)
    {
        lv_coord_t x = get_x(config, graph, level);
        display_graph_draw_line(draw, graph->obj, (lv_point_t){x, 0}, (lv_point_t){x, bottom}, &line);
    }

    for (int32_t level = 0; level > config->min_output; level -= GRID_STEP_DB)
    {
        lv_coord_t y = get_y(config, graph, level);
        display_graph_draw_line(draw, graph->obj, (lv_point_t){0, y}, (lv_point_t){right, y}, &line);
    }

    // where nothing is changed
    line.color = lv_color_hex(COLOR_MUTED);
    line.opa = LV_OPA_50;
    display_graph_draw_line(draw, graph->obj, (lv_point_t){0, get_y(config, graph, config->min_input)}, (lv_point_t){right, get_y(config, graph, 0)}, &line);
}

static void draw_graph(lv_event_t* e)
{
    lv_draw_ctx_t* draw = lv_event_get_draw_ctx(e);
    const tPage* page = lv_event_get_user_data(e);
    bool is_large = lv_event_get_target(e) == page->large.obj;
    const tGraph* graph = is_large ? &page->large : &page->small;
    lv_draw_line_dsc_t line;

    draw_grid(draw, get_config(page), graph);
    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(COLOR_CREAM);
    line.width = is_large ? 4 : 3;
    line.round_start = 1;
    line.round_end = 1;
    for (uint32_t index = 1; index < graph->corner_count; index++)
    {
        bool is_guess = (get_config(page)->finish == FINISH_COMP) && (index == graph->corner_count - 1);
        (is_guess ? display_graph_draw_dashes : display_graph_draw_line)(draw, graph->obj, graph->corners[index - 1], graph->corners[index], &line);
    }
    display_graph_draw_dot(draw, graph->obj, graph->dots[DOT_LEVEL], COLOR_SECOND, get_dot_radius(graph));
    display_graph_draw_dot(draw, graph->obj, graph->dots[DOT_THRESHOLD], COLOR_ACCENT, get_dot_radius(graph));
}

static lv_point_t get_finger(void)
{
    lv_point_t point;

    lv_indev_get_point(lv_indev_get_act(), &point);
    return point;
}

static void grab_nearest_dot(const tPage* page)
{
    const tGraph* graph = &page->large;
    int32_t nearest = INT32_MAX;

    drag_start = get_finger();
    for (uint32_t dot = 0; dot < DOT_COUNT; dot++)
    {
        int32_t x = drag_start.x - graph->obj->coords.x1 - graph->dots[dot].x;
        int32_t y = drag_start.y - graph->obj->coords.y1 - graph->dots[dot].y;

        if (x * x + y * y < nearest)
        {
            nearest = x * x + y * y;
            dragged_dot = dot;
        }
    }
    start_value = lv_slider_get_value(*get_config(page)->sliders[dragged_dot]);
}

// The slider sends the value to the pedal, the same as with the knob
static void move_dot(tPage* page)
{
    const tConfig* config = get_config(page);
    lv_obj_t* slider = *config->sliders[dragged_dot];
    lv_point_t finger = get_finger();
    float step = (dragged_dot == DOT_THRESHOLD)
        ? (float)(finger.x - drag_start.x) * -config->min_input / lv_obj_get_width(page->large.obj)
        : (float)(drag_start.y - finger.y) * (config->max_output - config->min_output) / lv_obj_get_height(page->large.obj);
    int32_t value = LV_CLAMP(lv_slider_get_min_value(slider), start_value + (int32_t)lroundf(step), lv_slider_get_max_value(slider));

    if (value != lv_slider_get_value(slider))
    {
        lv_slider_set_value(slider, value, LV_ANIM_OFF);
        lv_event_send(slider, LV_EVENT_VALUE_CHANGED, NULL);
        show_page(page);
    }
}

static void graph_event(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    tPage* page = lv_event_get_user_data(e);

    if (code == LV_EVENT_PRESSED)
    {
        grab_nearest_dot(page);
    }
    else if (code == LV_EVENT_PRESSING)
    {
        move_dot(page);
    }
    else if ((code == LV_EVENT_RELEASED) || (code == LV_EVENT_PRESS_LOST))
    {
        lv_event_send(*get_config(page)->sliders[dragged_dot], LV_EVENT_RELEASED, NULL);
    }
}

static void create_graph(tPage* page, tGraph* graph, lv_obj_t* parent, const lv_area_t* area)
{
    graph->obj = display_create_box(parent, area->x1, area->y1, lv_area_get_width(area), lv_area_get_height(area));
    display_style_sunken(graph->obj);
    lv_obj_add_flag(graph->obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(graph->obj, draw_graph, LV_EVENT_DRAW_MAIN_END, page);
}

static void create_marks(const tConfig* config, const tGraph* graph)
{
    char text[12];

    lv_obj_update_layout(graph->obj);
    for (int32_t level = 0; level > config->min_input; level -= GRID_STEP_DB)
    {
        lv_snprintf(text, sizeof(text), "%d dB", (int)level);
        display_graph_add_mark(graph->obj, text, LV_ALIGN_TOP_LEFT, 6, get_y(config, graph, level) + 2);
        if (level < 0)
        {
            display_graph_add_mark(graph->obj, text, LV_ALIGN_BOTTOM_LEFT, get_x(config, graph, level) + 5, -4);
        }
    }
}

static void close_clicked(lv_event_t* e)
{
    display_set_hidden(lv_obj_get_parent(lv_event_get_target(e)), true);
}

static void help_clicked(lv_event_t* e)
{
    display_help_open(is_open(&Pages[DYNAMICS_GATE]) ? HELP_GATE_GRAPH : HELP_COMP_GRAPH);
}

static void open_clicked(lv_event_t* e)
{
    tPage* page = lv_event_get_user_data(e);
    const tConfig* config = get_config(page);

    if (page->overlay == NULL)
    {
        page->overlay = display_graph_overlay_create(config->title, close_clicked, help_clicked);
        create_graph(page, &page->large, page->overlay, &LargeArea);
        lv_obj_add_event_cb(page->large.obj, graph_event, LV_EVENT_ALL, page);
        create_marks(config, &page->large);
        if (config->finish == FINISH_COMP)
        {
            display_graph_add_note(page->large.obj, "The dashed part is an estimate");
        }
        for (uint32_t index = 0; index < BOX_COUNT; index++)
        {
            static const uint32_t Colors[BOX_COUNT] = {COLOR_ACCENT, COLOR_SECOND, COLOR_SOFT};
            page->boxes[index] = (tValueBox){.name = config->names[index], .zoom_title = config->names[index], .color = Colors[index],
                .slider = *config->sliders[index], .slider_label = *config->labels[index], .divider = 1, .finish = config->finish};
            display_value_box_create(&page->boxes[index], page->overlay, index, BOX_COUNT);
        }
    }
    display_set_hidden(page->overlay, false);
    lv_obj_move_foreground(page->overlay);
    show_page(page);
}

void display_dynamics_create(tDynamics id)
{
    tPage* page = &Pages[id];

    create_graph(page, &page->small, display_front_get_tab(), &SmallArea);
    lv_obj_add_event_cb(page->small.obj, open_clicked, LV_EVENT_CLICKED, page);
    display_graph_add_hint(page->small.obj);
}

void display_dynamics_refresh(void)
{
    for (uint32_t id = 0; id < DYNAMICS_COUNT; id++)
    {
        show_page(&Pages[id]);
    }
}
