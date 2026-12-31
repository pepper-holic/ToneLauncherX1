#ifndef _DISPLAY_CABINET_H
#define _DISPLAY_CABINET_H

#include <stdbool.h>

bool display_cabinet_is_open(void);

// The two microphones in front of the VIR cabinet, to be moved with a finger
void display_cabinet_open(void);
void display_cabinet_refresh(void);

#endif
