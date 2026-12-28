#include "sdkconfig.h"


#include <math.h>
#include <stdio.h>
#include <string.h>
#include "lvgl.h"
#include "display_eq_graph.h"
#include "display_value_box.h"
#include "display_widgets.h"

#define LOWEST_FREQUENCY        40.0f
#define FREQUENCY_RATIO         250.0f      // up to 10 kHz
#define VISIBLE_DB              16.0f
#define COLOR_GRID              0x262626
#define COLOR_NAMED_GRID        0x3C3C3C
#define MARK_HEIGHT             18

static const uint32_t BandColors[EQ_BAND_COUNT] = {COLOR_ACCENT, COLOR_SECOND, COLOR_THIRD};

// logarithmic: each octave has the same width
static const struct
{
    uint16_t frequency;
    const char* name;
} Grid[] =
{
    {50, "50"}, {60, NULL}, {70, NULL}, {80, NULL}, {90, NULL},
    {100, "100"}, {200, "200"}, {300, NULL}, {400, NULL}, {500, "500"}, {600, NULL}, {700, NULL}, {800, NULL}, {900, NULL},
    {1000, "1k"}, {2000, "2k"}, {3000, NULL}, {4000, NULL}, {5000, "5k"}, {6000, NULL}, {7000, NULL}, {8000, NULL}, {9000, NULL}
};

static const int8_t Levels[] = {12, 6, 0, -6, -12};

uint32_t display_eq_graph_get_color(tEqBand band)
{
    return BandColors[band];
}

static lv_coord_t get_x(const tEqGraph* graph, float frequency)
{
    return lroundf(logf(frequency / LOWEST_FREQUENCY) / logf(FREQUENCY_RATIO) * (lv_obj_get_width(graph->obj) - 1));
}

static lv_coord_t get_y(const tEqGraph* graph, float db)
{
    float half = (lv_obj_get_height(graph->obj) - 1) / 2.0f;

    return lroundf(half - LV_CLAMP(-VISIBLE_DB, db, VISIBLE_DB) / VISIBLE_DB * half);
}

float display_eq_graph_get_frequency(const tEqGraph* graph, lv_coord_t x)
{
    return LOWEST_FREQUENCY * powf(FREQUENCY_RATIO, (float)x / (lv_obj_get_width(graph->obj) - 1));
}

float display_eq_graph_get_knob_change(const tEqGraph* graph, tEqBand band, lv_coord_t distance)
{
    float half = (lv_obj_get_height(graph->obj) - 1) / 2.0f;
    float db = -distance / half * VISIBLE_DB;

    // a shelf only has half of its gain at its frequency, where the dot is
    return eq_curve_db_to_knob((band == EQ_MID) ? db : 2 * db) - eq_curve_db_to_knob(0);
}

static lv_coord_t get_dot_radius(const tEqGraph* graph)
{
    return graph->is_large ? 15 : 5;
}

static void draw_grid(lv_draw_ctx_t* draw, const tEqGraph* graph)
{
    lv_coord_t bottom = lv_obj_get_height(graph->obj) - 1;
    lv_coord_t right = lv_obj_get_width(graph->obj) - 1;
    lv_draw_line_dsc_t line;

    lv_draw_line_dsc_init(&line);
    line.width = 1;
    for (uint32_t index = 0; index < sizeof(Grid) / sizeof(Grid[0]); index++)
    {
        lv_coord_t x = get_x(graph, Grid[index].frequency);
        line.color = lv_color_hex((Grid[index].name != NULL) ? COLOR_NAMED_GRID : COLOR_GRID);
        display_graph_draw_line(draw, graph->obj, (lv_point_t){x, 0}, (lv_point_t){x, bottom}, &line);
    }
    for (uint32_t index = 0; graph->is_large && (index < sizeof(Levels)); index++)
    {
        lv_coord_t y = get_y(graph, Levels[index]);
        line.color = lv_color_hex(COLOR_NAMED_GRID);
        display_graph_draw_line(draw, graph->obj, (lv_point_t){0, y}, (lv_point_t){right, y}, &line);
    }
    line.color = lv_color_hex(COLOR_MUTED);
    line.opa = LV_OPA_50;
    display_graph_draw_line(draw, graph->obj, (lv_point_t){0, get_y(graph, 0)}, (lv_point_t){right, get_y(graph, 0)}, &line);
}

static void draw_graph(lv_event_t* e)
{
    lv_draw_ctx_t* draw = lv_event_get_draw_ctx(e);
    const tEqGraph* graph = lv_event_get_user_data(e);
    lv_draw_line_dsc_t line;

    draw_grid(draw, graph);
    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(COLOR_CREAM);
    line.width = graph->is_large ? 4 : 3;
    line.round_start = 1;
    line.round_end = 1;
    for (uint32_t index = 1; index < EQ_GRAPH_POINTS; index++)
    {
        display_graph_draw_line(draw, graph->obj, graph->curve[index - 1], graph->curve[index], &line);
    }
    for (uint32_t band = 0; band < EQ_BAND_COUNT; band++)
    {
        display_graph_draw_dot(draw, graph->obj, graph->dots[band], BandColors[band], get_dot_radius(graph));
    }
}

static void show_tags(tEqGraph* graph, const tEqSettings* settings, const float* frequencies)
{
    char texts[EQ_BAND_COUNT][GRAPH_TAG_LENGTH];

    for (uint32_t band = 0; band < EQ_BAND_COUNT; band++)
    {
        // adding 0 turns -0 into 0
        float gain = roundf(eq_curve_get_gain(settings, frequencies[band]) * 10) / 10 + 0.0f;
        snprintf(texts[band], sizeof(texts[band]), "%+.1f dB  %.0f Hz", gain, frequencies[band]);
    }
    display_graph_tags_show(&graph->tags, graph->obj, EQ_BAND_COUNT, graph->dots, BandColors, texts);
}

void display_eq_graph_show(tEqGraph* graph, const tEqSettings* settings)
{
    const float frequencies[EQ_BAND_COUNT] = {settings->bass_freq, settings->mid_freq, settings->treble_freq};

    // before the pedal reported anything
    if ((settings->bass_freq <= 0) || (settings->mid_freq <= 0) || (settings->treble_freq <= 0) || (settings->mid_q <= 0)
        || (memcmp(settings, &graph->settings, sizeof(*settings)) == 0))
    {
        return;
    }

    graph->settings = *settings;
    lv_obj_update_layout(graph->obj);
    for (uint32_t index = 0; index < EQ_GRAPH_POINTS; index++)
    {
        lv_coord_t x = index * (lv_obj_get_width(graph->obj) - 1) / (EQ_GRAPH_POINTS - 1);
        float gain = eq_curve_get_gain(settings, display_eq_graph_get_frequency(graph, x));
        graph->curve[index] = (lv_point_t){x, get_y(graph, gain)};
    }
    for (uint32_t band = 0; band < EQ_BAND_COUNT; band++)
    {
        // the curve may leave the graph, the dots have to stay
        lv_coord_t radius = get_dot_radius(graph);
        lv_coord_t y = get_y(graph, eq_curve_get_gain(settings, frequencies[band]));
        graph->dots[band] = (lv_point_t){get_x(graph, frequencies[band]), LV_CLAMP(radius, y, lv_obj_get_height(graph->obj) - 1 - radius)};
    }
    if (graph->is_large)
    {
        show_tags(graph, settings, frequencies);
    }
    lv_obj_invalidate(graph->obj);
}

static void create_marks(const tEqGraph* graph)
{
    for (uint32_t index = 0; index < sizeof(Grid) / sizeof(Grid[0]); index++)
    {
        if (Grid[index].name != NULL)
        {
            display_graph_add_mark(graph->obj, Grid[index].name, LV_ALIGN_BOTTOM_LEFT, get_x(graph, Grid[index].frequency) + 5, -4);
        }
    }
    for (uint32_t index = 0; index < sizeof(Levels); index++)
    {
        char text[12];
        lv_snprintf(text, sizeof(text), (Levels[index] > 0) ? "+%d dB" : "%d dB", Levels[index]);
        display_graph_add_mark(graph->obj, text, LV_ALIGN_TOP_RIGHT, -6, get_y(graph, Levels[index]) - MARK_HEIGHT);
    }
}

void display_eq_graph_create(tEqGraph* graph, lv_obj_t* parent, const lv_area_t* area, bool is_large)
{
    static const tEqSettings Flat = {5, 300, 5, 0.7f, 750, 5, 1900};

    graph->is_large = is_large;
    graph->obj = display_create_box(parent, area->x1, area->y1, lv_area_get_width(area), lv_area_get_height(area));
    display_style_sunken(graph->obj);
    lv_obj_add_flag(graph->obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(graph->obj, draw_graph, LV_EVENT_DRAW_MAIN_END, graph);
    display_eq_graph_show(graph, &Flat);

    if (is_large)
    {
        create_marks(graph);
        display_graph_add_note(graph->obj, "dB is an estimate");
    }
}
