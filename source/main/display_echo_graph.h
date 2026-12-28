#ifndef _DISPLAY_ECHO_GRAPH_H
#define _DISPLAY_ECHO_GRAPH_H

#include "lvgl.h"

#define ECHO_DOT_COUNT          2

typedef struct
{
    bool is_reverb;
    bool is_ping_pong;          // every second one goes down
    int32_t start;              // msec. Time of the delay or pre-delay of the reverb
    int32_t mix;                // percent
    int32_t feedback;           // percent, only of the delay
    int32_t tail;               // msec, only of the reverb
} tEchoShape;

typedef struct
{
    lv_obj_t* obj;
    bool is_large;
    tEchoShape shape;
    int32_t range;              // msec
    lv_point_t dots[ECHO_DOT_COUNT];
} tEchoGraph;

void display_echo_graph_create(tEchoGraph* graph, lv_obj_t* parent, const lv_area_t* area, bool is_large);

// draws only if something changed
void display_echo_graph_show(tEchoGraph* graph, const tEchoShape* shape);

// for dragging: msec and percent of one pixel
float display_echo_graph_get_time_step(const tEchoGraph* graph);
float display_echo_graph_get_level_step(const tEchoGraph* graph);

#endif
