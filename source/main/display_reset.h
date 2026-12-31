#ifndef _DISPLAY_RESET_H
#define _DISPLAY_RESET_H

#include "tone_origin.h"

// Asks which tone comes back: that of the selection, or the reference tone for this effect or the whole preset.
// Without a single effect, as on the Global page, there is no line for it
void display_reset_open(tToneEffect effect);

const char* display_reset_get_effect_name(tToneEffect effect);      // of a single one

#endif
