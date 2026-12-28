#ifndef _DISPLAY_PLATE_H
#define _DISPLAY_PLATE_H

#include "lvgl.h"

// Name plates below the knobs of the tab that display_front_create() was called for last

void display_plate_add_list(lv_obj_t* name, lv_obj_t* list, lv_coord_t x, lv_coord_t width);

void display_plate_add_button(const char* name, lv_coord_t x, lv_coord_t width, lv_event_cb_t callback);

#endif
