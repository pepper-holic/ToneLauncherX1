#ifndef _DISPLAY_SAVE_H
#define _DISPLAY_SAVE_H

#include "lvgl.h"

// Asks where the current tone should be saved: in a scene, or as the one that a reset brings back
void display_save_open(void);

// opens it. The green icon tells it apart from the scenes next to it
void display_save_create_button(lv_obj_t* parent, lv_coord_t x, lv_coord_t y, lv_coord_t width, lv_coord_t height);

#endif
