#ifndef _DISPLAY_DIAL_H
#define _DISPLAY_DIAL_H

#include <stdbool.h>
#include "lvgl.h"
#include "display_skin.h"

#define DIAL_SWEEP_DEGREES      270

typedef struct
{
    int32_t min;
    int32_t max;
    int32_t value;
    int32_t divider;            // 10 if the numbers above are tenths
    tKnobType type;
    uint32_t scale_color;
    char text[16];              // shown on the knob. The scale is lit if there is one
} tDial;

// Draws an amplifier style knob that fills the object. The caller keeps "dial" alive as long as the object
lv_obj_t* display_dial_create(lv_obj_t* parent, tDial* dial);

// redraws only when something changed
void display_dial_set(lv_obj_t* obj, int32_t min, int32_t max, int32_t value);

#endif
