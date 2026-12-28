#ifndef _DISPLAY_CHAIN_H
#define _DISPLAY_CHAIN_H

#include "lvgl.h"

#define CHAIN_HEIGHT            84

// Covers the tab buttons with a chain of pedals, in the order of the signal. Touching one opens its tab
void display_chain_create(lv_obj_t* tab_view);

// call regularly, updates the lamps and the order
void display_chain_refresh(void);

#endif
