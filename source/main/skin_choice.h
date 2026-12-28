#pragma once

#include <stdint.h>
#include "esp_err.h"

// The picture of a preset: the one that was chosen for its name, or one that fits the name.
// It belongs to the name and not to the number, so it stays right when the presets in the pedal are moved
#define SKIN_AUTOMATIC  0xFF

void skin_choice_load(void);
uint8_t skin_choice_get(const char* name);

// not thread safe, for use by the control task
void skin_choice_set(const char* name, uint8_t skin);       // SKIN_AUTOMATIC forgets what was chosen
esp_err_t skin_choice_save(void);
esp_err_t skin_choice_clear(void);
