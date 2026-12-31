#pragma once

#include <stddef.h>
#include "lvgl.h"

// Covers the screen with one line of text and the keyboard, and goes away together with "parent".
// "on_done" gets the new text without spaces around it, and isn't called after Cancel
void display_text_editor_open(lv_obj_t* parent, const char* title, const char* text, size_t max_bytes, void (*on_done)(const char* text));
