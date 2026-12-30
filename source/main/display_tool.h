#ifndef _DISPLAY_TOOL_H
#define _DISPLAY_TOOL_H

#include <stdbool.h>
#include "lvgl.h"

// Buttons like in audio plug-ins: only an icon and a text on a dark bar, with thin lines between them
#define BAR_HEIGHT              60

// over the whole width, "is_below" puts the line at its lower edge
lv_obj_t* display_create_bar(lv_obj_t* parent, lv_coord_t y, lv_coord_t height, bool is_below);

// Icon and text next to each other. The icon can be "". Child 0 is the label
lv_obj_t* display_create_tool(lv_obj_t* parent, const char* icon, const char* text, lv_coord_t x, lv_coord_t width, lv_coord_t height,
    lv_event_cb_t callback);
// the icon in the accent color, for the one that saves
void display_tool_light_icon(lv_obj_t* tool, const char* icon, const char* text);
void display_tool_set_text(lv_obj_t* tool, const char* icon, const char* text);

// large icon above the text
lv_obj_t* display_create_icon_tool(lv_obj_t* parent, const char* icon, const char* text, lv_coord_t x, lv_coord_t width, lv_coord_t height,
    lv_event_cb_t callback);

// thin line at the left edge
void display_tool_add_line(lv_obj_t* tool);

// for one that can be switched on
void display_tool_set_lit(lv_obj_t* tool, bool is_lit);

// takes the box away from any button
void display_style_flat(lv_obj_t* button);

#endif
