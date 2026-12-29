#pragma once

#include <stdbool.h>
#include <stdint.h>

// Similar pictures were merged into one per kind of amp or pedal. The old numbers can still be saved in a controller
uint8_t skin_get_merged(uint8_t skin);      // the picture that is used for it, most of the time the same number
bool skin_is_merged(uint8_t skin);          // it has no picture of its own

// a similar picture for one that is missing in an older skins partition
uint8_t skin_get_older(uint8_t skin);
