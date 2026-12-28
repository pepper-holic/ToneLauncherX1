/*
 Korean text for the 800x480 UI. Other displays keep the English text
*/

#ifndef _DISPLAY_KOREAN_H
#define _DISPLAY_KOREAN_H

#ifdef __cplusplus
extern "C" {
#endif

// returns the Korean text, or the same pointer if there is no translation
const char* ui_text(const char* english);

// translates the hint of the preset description. Call once, after ui_init()
void display_korean_init(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
