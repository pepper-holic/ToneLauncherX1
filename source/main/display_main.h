#ifndef _DISPLAY_MAIN_H
#define _DISPLAY_MAIN_H

#include "lvgl.h"
#include "display_stage.h"

void display_main_filter_touch(lv_indev_data_t *data);

// Arranges the main screen: the amplifier, the preset, the signal chain and the buttons.
// Call once, after display_knobs_init()
void display_main_init(void);

#endif
