/*
 Preset list and settings reset for the 800x480 touch UI
*/

#ifndef _DISPLAY_MENU_H
#define _DISPLAY_MENU_H

#ifdef __cplusplus
extern "C" {
#endif

// call once, after ui_init() and before the display task starts
void display_menu_init(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
