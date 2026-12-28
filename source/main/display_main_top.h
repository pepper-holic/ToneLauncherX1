#ifndef _DISPLAY_MAIN_TOP_H
#define _DISPLAY_MAIN_TOP_H

#include "lvgl.h"

// top bar of the main screen: bank, tempo that can be tapped, and the connections
void display_main_top_init(void);

// colors of the connection icons
void display_main_top_refresh(void);

void display_main_style_text(lv_obj_t* label, const lv_font_t* font, uint32_t color);

#endif
