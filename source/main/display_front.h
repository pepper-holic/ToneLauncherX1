#ifndef _DISPLAY_FRONT_H
#define _DISPLAY_FRONT_H

#include "lvgl.h"
#include "display_skin.h"

// Parts of an amplifier front or a pedal in a settings tab. The sliders and switches of screens.c move to a
// hidden holder: they keep the values, so that everything that reads or sets them keeps working.

// everything that is added next goes into this tab. "has_side" keeps space for a lamp or a stomp switch
void display_front_create(lv_obj_t* tab, tFinish finish, bool has_side);

// "divider" is 10 for sliders that count in tenths. "columns" is the number of knobs in this tab
void display_front_add_knob(lv_obj_t* name, lv_obj_t* slider, lv_obj_t* value, int32_t divider, uint8_t column, uint8_t columns);

// drop-down list that takes the place of a knob while it is synced to the tempo
void display_front_add_knob_list(lv_obj_t* list, uint8_t column, uint8_t columns);

// The last "count" knobs use the whole width when the last of them is hidden, "list" belongs to the first. For one tab
void display_front_spread_knobs(uint8_t count, lv_obj_t* list);

// the amplifier has a lamp to touch at the right side, a pedal has a lamp and a stomp switch
void display_front_add_enable(lv_obj_t* name, lv_obj_t* old_switch);

// for parts that are made elsewhere, see display_plate.h
lv_obj_t* display_front_get_tab(void);
tFinish display_front_get_finish(void);
void display_front_style_label(lv_obj_t* label, uint32_t color);
void display_front_hide(lv_obj_t* obj);

// call regularly, shows changes of the values
void display_front_refresh(void);

#endif
