#ifndef _DISPLAY_GRAPH_TAG_H
#define _DISPLAY_GRAPH_TAG_H

#include "lvgl.h"

#define GRAPH_TAG_MAX           3
#define GRAPH_TAG_LENGTH        32

// Small values next to the points of a large graph, that move with them
typedef struct
{
    lv_obj_t* labels[GRAPH_TAG_MAX];        // NULL before they are shown for the first time
} tGraphTags;

// Placed where they stay inside the graph and off the other points
void display_graph_tags_show(tGraphTags* tags, lv_obj_t* graph, uint32_t count, const lv_point_t* dots, const uint32_t* colors,
    char texts[][GRAPH_TAG_LENGTH]);

#endif
