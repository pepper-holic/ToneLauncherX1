#ifndef _DISPLAY_TOGGLE_H
#define _DISPLAY_TOGGLE_H

#include "lvgl.h"

// Parts of a real pedal, below the knobs of the tab that display_front_create() was called for last.
// The switches and lists of screens.c move to a hidden holder and keep the values, as with the knobs

typedef struct
{
    const char* name;
    const char* left;
    const char* right;
    lv_coord_t x;
    lv_coord_t width;
} tToggleLook;

// "old_control" is a switch, or a list with two entries. "old_label" was its name
void display_toggle_add(lv_obj_t* old_label, lv_obj_t* old_control, const tToggleLook* look);

typedef struct
{
    const char* const* names;
    const char* group;          // name of the first buttons, which then have their own names inside. Or NULL
    uint8_t group_size;
    lv_coord_t x;
    lv_coord_t width;
} tButtonsLook;

// a row of buttons, one for each entry of the list. The chosen one is lit
void display_toggle_add_buttons(lv_obj_t* old_label, lv_obj_t* old_list, const tButtonsLook* look);

// call regularly, shows changes of the values
void display_toggle_refresh(void);

#endif
