#ifndef _PRESET_FAVORITES_H
#define _PRESET_FAVORITES_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// favourites belong to the preset itself, so they follow it when the preset order changes
void preset_favorites_load(void);
bool preset_favorites_is_set(uint8_t preset);
void preset_favorites_set(uint8_t preset, bool is_favorite);

// writes to flash. Call control_request_save_favorites() instead, from other tasks
esp_err_t preset_favorites_save(void);
esp_err_t preset_favorites_clear(void);

#endif
