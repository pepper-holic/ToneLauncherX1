#ifndef _CABINET_CHOICE_H
#define _CABINET_CHOICE_H

#include <stdint.h>

// The pedal has one value for the type of the cabinet and for off, so the type is lost when it is switched off.
// Returns the value for the other state. For use by the display task
float cabinet_choice_toggle(uint16_t preset, float current);

#endif
