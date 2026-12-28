#ifndef _DISPLAY_VALUE_BOX_H
#define _DISPLAY_VALUE_BOX_H

#include "lvgl.h"
#include "display_dial.h"
#include "display_skin.h"

#define VALUE_BOX_HEIGHT        68

// Values below a graph. A touch opens the large knob for one of them
typedef struct
{
    // set these before it is created
    const char* name;
    const char* zoom_title;
    uint32_t color;
    lv_obj_t* slider;           // of the large knob, and its text
    lv_obj_t* slider_label;
    int32_t divider;
    tFinish finish;

    lv_obj_t* value;            // shows any text
    lv_obj_t* anchor;           // the large knob grows out of it
    tDial dial;
} tValueBox;

// one of "count" in a row at the bottom. "box" has to stay in memory
void display_value_box_create(tValueBox* box, lv_obj_t* overlay, uint32_t index, uint32_t count);

// Screen with a graph, that belongs to a page with knobs. The button in the header goes back to the knobs
lv_obj_t* display_graph_overlay_create(const char* title, lv_event_cb_t close_callback, lv_event_cb_t help_callback);

// for drawing a graph, positions are relative to it
void display_graph_draw_line(lv_draw_ctx_t* draw, const lv_obj_t* graph, lv_point_t from, lv_point_t to, const lv_draw_line_dsc_t* line);
void display_graph_draw_dashes(lv_draw_ctx_t* draw, const lv_obj_t* graph, lv_point_t from, lv_point_t to, const lv_draw_line_dsc_t* line);
void display_graph_draw_dot(lv_draw_ctx_t* draw, const lv_obj_t* graph, lv_point_t center, uint32_t color, lv_coord_t radius);

// tells what isn't known for sure
void display_graph_add_note(lv_obj_t* graph, const char* text);

// number at an axis of a large graph
void display_graph_add_mark(lv_obj_t* graph, const char* text, lv_align_t align, lv_coord_t x, lv_coord_t y);

// at the corner of a small graph, tells that it can be opened
void display_graph_add_hint(lv_obj_t* graph);

#endif
