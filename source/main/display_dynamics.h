#ifndef _DISPLAY_DYNAMICS_H
#define _DISPLAY_DYNAMICS_H

typedef enum
{
    DYNAMICS_GATE,
    DYNAMICS_COMP,
    DYNAMICS_COUNT
} tDynamics;

// Small graph of the output level for each input level, on the page that display_front_create() was called for last.
// A touch opens the large one, where the points can be moved with a finger
void display_dynamics_create(tDynamics id);

// call regularly. The graphs follow the sliders of the knobs
void display_dynamics_refresh(void);

#endif
