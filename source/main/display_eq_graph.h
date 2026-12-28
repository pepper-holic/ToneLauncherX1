#ifndef _DISPLAY_EQ_GRAPH_H
#define _DISPLAY_EQ_GRAPH_H

#include <stdbool.h>
#include "lvgl.h"
#include "display_graph_tag.h"
#include "eq_curve.h"

#define EQ_GRAPH_POINTS         97

typedef enum
{
    EQ_BASS,
    EQ_MID,
    EQ_TREBLE,
    EQ_BAND_COUNT
} tEqBand;

typedef struct
{
    lv_obj_t* obj;
    bool is_large;              // with the frequencies and dots for fingers
    tEqSettings settings;
    lv_point_t curve[EQ_GRAPH_POINTS];
    lv_point_t dots[EQ_BAND_COUNT];
    tGraphTags tags;
} tEqGraph;

// "graph" has to stay in memory
void display_eq_graph_create(tEqGraph* graph, lv_obj_t* parent, const lv_area_t* area, bool is_large);

// draws again only if something changed
void display_eq_graph_show(tEqGraph* graph, const tEqSettings* settings);

// for a finger, positions are relative to the graph
float display_eq_graph_get_frequency(const tEqGraph* graph, lv_coord_t x);
// that moves the dot, and the curve below it, by this distance. Down is positive
float display_eq_graph_get_knob_change(const tEqGraph* graph, tEqBand band, lv_coord_t distance);

uint32_t display_eq_graph_get_color(tEqBand band);

#endif
