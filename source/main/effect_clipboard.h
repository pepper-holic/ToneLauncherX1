#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "tone_origin.h"

// Settings of effects that were copied from a preset, one of each kind. Gone after a restart. Thread safe
bool effect_clipboard_copy(tToneEffect effect, uint16_t preset);            // of the current tone
bool effect_clipboard_has(tToneEffect effect, uint16_t* preset);            // the one it came from
bool effect_clipboard_get(tToneEffect effect, float* values);               // changes only those of the effect, see tone_origin_get_range()
