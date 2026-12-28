#ifndef _TONE_ORIGIN_H
#define _TONE_ORIGIN_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// The tone of each preset that a reset brings back: the one the user saved, or else the one that the controller saw first. The pedal overwrites its presets with
// every change, so it can't tell. A preset with another name gets a new one.

// in the order of the pages of the settings
typedef enum
{
    TONE_EFFECT_GATE,
    TONE_EFFECT_COMP,
    TONE_EFFECT_AMP,
    TONE_EFFECT_EQ,
    TONE_EFFECT_MOD,
    TONE_EFFECT_DELAY,
    TONE_EFFECT_REVERB,
    TONE_EFFECT_ALL                 // the whole tone
} tToneEffect;

// call once at startup
void tone_origin_load(void);

// thread safe. False if there is none for a preset of this name
bool tone_origin_get(uint16_t preset, const char* name, float* values);     // TONEX_PARAM_LAST values

// The parameters of the effect, "end" is the one after its last
bool tone_origin_get_range(tToneEffect effect, uint16_t* first, uint16_t* end);

// All presets are read when the pedal is connected, only for use by the USB task. Nothing is kept if the reading
// stops, or if the preset is changed meanwhile, as the replies don't say which preset they are of
void tone_origin_start(uint16_t active_preset);
void tone_origin_check_active(uint16_t active_preset);
void tone_origin_receive(uint16_t preset, const char* name, const uint8_t* data, uint16_t length);
bool tone_origin_finish(void);          // true if there is something to save

// the current tone, instead of the first one. For use by the USB task, false if it isn't possible
bool tone_origin_keep_current(uint16_t preset, const char* name);

// writes the new ones to the flash, for use by the control task
esp_err_t tone_origin_save(void);

#endif
