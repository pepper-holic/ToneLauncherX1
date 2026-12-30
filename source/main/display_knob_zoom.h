#ifndef _DISPLAY_KNOB_ZOOM_H
#define _DISPLAY_KNOB_ZOOM_H

#include <stdbool.h>
#include "lvgl.h"
#include "display_skin.h"

typedef struct
{
    lv_obj_t* small_dial;       // made with display_dial_create()
    lv_obj_t* slider;           // hidden, holds the value and sends it to the pedal
    lv_obj_t* value_label;      // text with unit as confirmed by the pedal. Its user data is the parameter index
    const char* name;
    tFinish finish;
    bool stays_open;            // until "Close". For places without room to slide down
} tZoomTarget;

// Select a static value readout instead of an animated dial at board startup.
void display_knob_zoom_use_numeric(void);
bool display_knob_zoom_tracking_touch(void);
bool display_knob_zoom_filter_gaps(void);
void display_knob_zoom_guard_toolbar(lv_obj_t* bar);
void display_knob_zoom_bind_value(lv_obj_t* label);

// For the events of a knob: true when the finger has stayed on it or moved up or down. A swipe sideways never opens it
bool display_knob_zoom_is_held(lv_event_t* e, bool graph_box);

// Grows the small knob to the middle of the screen while the finger is down. Up or down turns it, letting go closes it,
// unless it stays open. Only call it from the event of the touch
void display_knob_zoom_open(const tZoomTarget* target);
bool display_knob_zoom_is_open(void);

// call regularly. Follows changes made elsewhere, and closes when the preset changes
void display_knob_zoom_refresh(void);

#endif
