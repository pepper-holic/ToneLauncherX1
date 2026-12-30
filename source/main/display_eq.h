#ifndef _DISPLAY_EQ_H
#define _DISPLAY_EQ_H

#include <stdbool.h>

// Small curve below the knobs of the EQ page. A touch opens the large one, where the bands can be moved with a finger
void display_eq_create(void);

// call regularly, shows the values of the pedal
void display_eq_refresh(void);

bool display_eq_is_dragging(void);

#endif
