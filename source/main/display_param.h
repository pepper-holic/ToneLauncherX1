#ifndef _DISPLAY_PARAM_H
#define _DISPLAY_PARAM_H

#include <stdbool.h>
#include "lvgl.h"

// Sliders for parameters that screens.c doesn't have. They hold whole numbers.
typedef struct
{
    lv_obj_t* slider;
    lv_obj_t* label;            // value with unit
} tParamSlider;

tParamSlider display_param_create(lv_obj_t* parent, uint16_t param, const char* unit);

// sends the value if the slider was made here. Returns false for any other slider
bool display_param_send(lv_obj_t* slider);

// call regularly, shows the values of the pedal
void display_param_refresh(void);

// the value of a parameter as the pedal reported it last. Returns false if it is not available
bool display_param_get(uint16_t param, float* value);

#endif
