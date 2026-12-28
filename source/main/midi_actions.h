#pragma once

#include <stdbool.h>
#include <stdint.h>

// What a MIDI program change can do instead of selecting a preset. The numbers are stored in the settings and
// used by web/presets.js: only add at the end
#define MIDI_ACTION_FIRST   200

bool midi_action_is_valid(int number);

// In performance mode, the four buttons of a Bluetooth footswitch are Rhythm, Lead, Solo and Boost. It sends a row of
// four numbers for each of its banks. What was chosen for a button on the web page, "target", stays
uint8_t midi_action_on_stage(uint8_t program, uint8_t target);

// The Chocolate sends these when two buttons change its bank: A+B and C+D. On stage they are the previous and the next preset.
// Returns 0 for any other message
uint8_t midi_action_of_bank_change(uint8_t control, uint8_t value);

// the control change that does it. "is_boost_on" as it is now
bool midi_action_get(uint8_t number, bool is_boost_on, uint8_t* control, uint8_t* value);
