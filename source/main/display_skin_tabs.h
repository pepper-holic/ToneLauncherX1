#pragma once

#include "lvgl.h"
#include "skin_order.h"

extern const char* const SkinTabNames[SKIN_SECTIONS];

#define SKIN_TABS_HEIGHT    48

// one for each section of the pictures. "chosen" gets the section
void display_skin_tabs_create(lv_obj_t* parent, lv_coord_t y, uint8_t section, void (*chosen)(uint8_t section));
