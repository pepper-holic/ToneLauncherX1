#ifndef _DISPLAY_ECHO_H
#define _DISPLAY_ECHO_H

#include <stdbool.h>
#include "lvgl.h"

typedef enum
{
    ECHO_DELAY,
    ECHO_REVERB,
    ECHO_COUNT
} tEcho;

// Small graph of what is heard after a note, on the page that display_front_create() was called for last.
// A touch opens the large one, where the points can be moved with a finger
void display_echo_create(tEcho id, lv_coord_t x, lv_coord_t width);

// call regularly. The graphs follow the sliders of the knobs
void display_echo_refresh(void);

bool display_reverb_is_dragging(void);

#endif
