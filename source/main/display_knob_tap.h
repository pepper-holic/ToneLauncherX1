#ifndef _DISPLAY_KNOB_TAP_H
#define _DISPLAY_KNOB_TAP_H

#include "lvgl.h"

#define KNOB_TAP_TIME_MS        300         // a longer touch isn't a tap

// Call it for each tap on a knob. The second one brings back the first value of the preset, as a reset does.
// The user data of the label is the parameter index
void display_knob_tapped(lv_obj_t* value_label);

#endif
