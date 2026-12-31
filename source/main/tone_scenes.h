#ifndef _TONE_SCENES_H
#define _TONE_SCENES_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// Several tones for each preset of the Tonex One, kept in the controller. A scene holds all parameters of a preset
#define TONE_SCENE_COUNT        3

// call once at startup, after nvs_flash_init()
void tone_scenes_load(void);

// thread safe
bool tone_scenes_is_saved(uint16_t preset, uint8_t scene);
bool tone_scenes_is_active(uint16_t preset, uint8_t scene);         // the current tone is the same as the scene
// The scene in use, or -1. After a change of the tone it is still the last one that was used or saved, and "is_changed" is set
int tone_scenes_get_current(uint16_t preset, bool* is_changed);
void tone_scenes_use(uint16_t preset, uint8_t scene);
void tone_scenes_forget_use(uint16_t preset);                       // another tone has replaced it
bool tone_scenes_capture(uint16_t preset, uint8_t scene);           // copies the current tone. Not stored until saved
bool tone_scenes_get(uint16_t preset, uint8_t scene, float* values); // TONEX_PARAM_LAST values

bool tone_scenes_has_any(uint16_t preset);
void tone_scenes_clear(uint16_t preset);                             // Not stored until saved

// All scenes of a preset from a file: "saved" has a bit for each. Not stored until saved
bool tone_scenes_set(uint16_t preset, uint8_t saved, const float* values);

// Puts the values that differ between "old_values" and "new_values" into the scenes, except where a scene has its
// own value. Returns false if no scene has changed
bool tone_scenes_merge(uint16_t preset, const float* old_values, const float* new_values);

// writes the scenes of a preset to the flash, for use by the control task
esp_err_t tone_scenes_save(uint16_t preset);

#endif
