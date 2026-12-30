#pragma once

#include <stdbool.h>
#include <stdint.h>

// Compares each preset with the last tone the controller has seen of it, and asks or acts if they are different.
// Only for use by the USB task

typedef enum
{
    TONE_ANSWER_LATER,
    TONE_ANSWER_CONTROLLER,
    TONE_ANSWER_PEDAL,
    TONE_ANSWER_PEDAL_AND_SCENES,       // the scenes get the changed values too
    TONE_ANSWER_CLEAR_SCENES
} tToneAnswer;

void tone_sync_preset_loaded(uint16_t preset, const char* name);
void tone_sync_preset_leaving(uint16_t new_preset);         // before its parameters are overwritten
void tone_sync_backup_restored(void);
void tone_sync_send_failed(void);                           // while the values of a tone were being sent
void tone_sync_answer(uint16_t preset, tToneAnswer answer, uint16_t active_preset);
void tone_sync_run(uint16_t active_preset, uint32_t time_ms);

// before a restart or when the pedal is gone. True if there is a preset to save
bool tone_sync_take_unsaved(uint16_t* preset);
