#ifndef _PLATFORM_LCD_H
#define _PLATFORM_LCD_H

#include <stdint.h>

// at once, without a restart. In units of 100 kHz, like LCD_PANEL_CONFIG_PIXEL_CLOCK_MIN
void platform_set_pixel_clock(uint32_t pixel_clock);

#endif
