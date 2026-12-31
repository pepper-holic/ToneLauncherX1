#ifndef _DISPLAY_PERFORMANCE_H
#define _DISPLAY_PERFORMANCE_H

#include <stdbool.h>

// large preset number and name for the stage. Hides everything that could be touched by accident
void display_performance_use_compact_buttons(void);
void display_performance_open(void);
bool display_performance_is_open(void);

#endif
