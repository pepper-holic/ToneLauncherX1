#ifndef _DISPLAY_DETAILS_H
#define _DISPLAY_DETAILS_H

#include <stdbool.h>
#include "lvgl.h"

// The description of the preset on the main screen, and its keyboard
// "area" is where the note can be. It is at the bottom of it
void display_details_init(const lv_area_t* area);
void display_details_refresh(void);
// of the lines that it takes from the name. 0 if there is no note
lv_coord_t display_details_get_height(void);

// of the current preset. Empty if there is none
const char* display_details_get_text(void);

// The keyboard is open for this preset. Then the text must not be replaced
bool display_details_is_writing(void);

#endif
