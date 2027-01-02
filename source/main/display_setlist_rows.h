#ifndef _DISPLAY_SETLIST_ROWS_H
#define _DISPLAY_SETLIST_ROWS_H

#include "lvgl.h"
#include "display_ws349.h"

#ifdef HAS_WS349_UI
#define SETLIST_ROW_HEIGHT      (ws349_active() ? strip_y(41) : 56)
#define SETLIST_ROWS_TOP        (ws349_active() ? strip_y(49) : HEADER_HEIGHT)
#else
#define SETLIST_ROW_HEIGHT      56
#define SETLIST_ROWS_TOP        HEADER_HEIGHT
#endif

// a number and the name of a preset, with a free space at the right
lv_obj_t* display_setlist_create_row(lv_obj_t* column, uint8_t index, lv_coord_t width, int number, uint8_t preset, lv_coord_t free_width);

// The songs of the setlist in a column that scrolls. Only as many rows as fit are made, and they move along with the
// scrolling, so a long setlist isn't slower than a short one. Calls on_changed after one of their keys changed it
void display_setlist_rows_create(lv_obj_t* column, lv_coord_t width, void (*on_changed)(void));
void display_setlist_rows_show(void);

#endif
