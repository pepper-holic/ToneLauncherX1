#ifndef _DISPLAY_KEYBOARD_H
#define _DISPLAY_KEYBOARD_H

#include "lvgl.h"

// Gives the keyboard Korean and English letters, there can be several. The text in its text area never gets longer than "max_bytes"
void display_keyboard_init(lv_obj_t* keyboard, size_t max_bytes);

// Call it while the keyboard is closed: the next text starts with the letters of the language of the screens
void display_keyboard_reset(lv_obj_t* keyboard);

#endif
