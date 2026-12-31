#ifndef _TONE_BACKUP_H
#define _TONE_BACKUP_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// A copy of the parameters of all presets of the Tonex One, kept in the controller. Without the tone models
#define TONE_BACKUP_PRESETS     20

// call once at startup, after tone_scenes_load()
void tone_backup_load(void);

// thread safe
bool tone_backup_is_saved(void);
bool tone_backup_get(uint16_t preset, float* values);       // TONEX_PARAM_LAST values

bool tone_backup_get_name(uint16_t preset, char* name);      // of the time of the backup, MAX_PRESET_NAME_LENGTH

uint32_t tone_backup_get_count(void);                        // complete ones since the start
// from a file. Not stored until saved
bool tone_backup_set(uint16_t preset, const char* name, const float* values);

// writes the backup to the flash, for use by the control task
esp_err_t tone_backup_save(void);

// Reading the presets one after the other, only for use by the USB task. The pedal doesn't say which preset it
// sends, so the names must match those of the sync. After a problem, nothing is kept and replies are ignored for a while
typedef enum
{
    TONE_BACKUP_NEXT,           // ask for tone_backup_get_wanted()
    TONE_BACKUP_COMPLETE,       // can be saved now
    TONE_BACKUP_WAIT
} tToneBackupStep;

void tone_backup_note_name(uint16_t preset, const char* name);
const char* tone_backup_get_synced_name(uint16_t preset);
void tone_backup_start(uint32_t time_ms);
bool tone_backup_is_reading(void);
uint16_t tone_backup_get_wanted(void);
tToneBackupStep tone_backup_receive(const char* name, const uint8_t* data, uint16_t length, uint32_t time_ms);
void tone_backup_fail(uint32_t time_ms);
bool tone_backup_check_failed(uint32_t time_ms);            // true once, when it is safe to go on
void tone_backup_stop(void);

// gets the TONEX_PARAM_LAST values out of the details of a preset
bool tone_backup_parse(const uint8_t* data, uint16_t length, float* values);

#endif
