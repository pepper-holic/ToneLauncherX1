#ifndef _DISPLAY_SLIDER_H
#define _DISPLAY_SLIDER_H

#include <stdbool.h>

// true while a slider is turned. Its value is then newer than the one the pedal reported last
bool display_slider_is_turning(void);

#endif
