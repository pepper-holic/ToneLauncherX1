#ifndef _TONE_SNAPSHOT_H
#define _TONE_SNAPSHOT_H

#include <stdbool.h>
#include <stdint.h>
#include "tone_origin.h"

// Remembers the parameters of the active preset as they were when it was loaded. The Tonex One
// saves every change at once, so this is the only way back.
// Only for use by the USB task.
void tone_snapshot_preset_loaded(uint16_t preset);
void tone_snapshot_preset_changing(uint16_t new_preset);
void tone_snapshot_check_active(uint16_t active_preset);    // stops sending if the pedal has changed the preset itself
void tone_snapshot_reset(void);

bool tone_snapshot_start_restore(uint16_t active_preset);

// sends a scene instead, in the same way
bool tone_snapshot_start_scene(uint16_t preset, uint8_t scene, uint16_t active_preset);

// sends the backup of the preset, see tone_backup.h
bool tone_snapshot_start_backup(uint16_t active_preset);
// sends the last tone that the controller has seen, see tone_memory.h
bool tone_snapshot_start_memory(uint16_t active_preset);
// sends one effect as it was at first, see tone_origin.h
bool tone_snapshot_start_origin(uint16_t active_preset, tToneEffect effect);
// from now on, this is what tone_snapshot_start_origin() sends. False if the preset isn't loaded or is being changed
bool tone_snapshot_keep_origin(uint16_t active_preset);
bool tone_snapshot_is_scene(void);
void tone_snapshot_stop(void);                              // the pedal doesn't take the values

bool tone_snapshot_is_restoring(void);                      // from any task
// gets the next parameter that must be sent. Returns false when the restore is complete
bool tone_snapshot_get_next_change(uint16_t* index, float* value);

#endif
