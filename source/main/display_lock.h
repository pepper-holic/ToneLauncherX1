#ifndef _DISPLAY_LOCK_H
#define _DISPLAY_LOCK_H

#include <stdbool.h>
#include "lvgl.h"

// Keeps touches away from everything on the screen until its bar is held. Footswitches and MIDI go on working
void display_lock_open(lv_obj_t* screen, lv_coord_t bar_height);
bool display_lock_is_open(void);

#endif
