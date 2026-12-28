#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "tonex_params.h"

// The last tone that the controller has seen of each preset of the Tonex One. It follows all changes made while the
// pedal is connected, so a difference means that the preset was changed without the controller

#define TONE_MEMORY_NO_PRESET   0xFFFF

typedef enum
{
    TONE_MEMORY_SAME,
    TONE_MEMORY_DIFFERENT,      // other values
    TONE_MEMORY_REPLACED        // another preset is in its place
} tToneMemoryResult;

typedef enum
{
    TONE_SYNC_ASK,
    TONE_SYNC_PEDAL,
    TONE_SYNC_CONTROLLER,
    TONE_SYNC_LAST
} tToneSync;

// call once at startup, after tone_scenes_load()
void tone_memory_load(void);

// Only for use by the USB task
void tone_memory_reset(void);
tToneMemoryResult tone_memory_preset_loaded(uint16_t preset, const char* name);
bool tone_memory_track(uint16_t active_preset, uint32_t time_ms, uint16_t* preset_to_save);     // true when it is time to save
bool tone_memory_keep_pedal(uint16_t preset);
void tone_memory_ask(tToneMemoryResult question);
void tone_memory_stop_asking(void);
void tone_memory_follow(void);                                  // the tone of the controller is being sent
void tone_memory_leave(uint16_t new_preset, bool keep_changes); // before the parameters are those of another preset

// thread safe. Takes over the last changes of the loaded preset, and returns true if there is a preset to save
void tone_memory_update(void);
bool tone_memory_take_unsaved(uint16_t* preset);

// thread safe
tToneMemoryResult tone_memory_get_question(uint16_t* preset);
uint32_t tone_memory_get_question_number(void);
bool tone_memory_get(uint16_t preset, float* values);           // TONEX_PARAM_LAST values
bool tone_memory_get_pedal(float* values);                      // the tone of the pedal that the question is about
void tone_memory_describe(uint16_t preset, char* text, size_t length);  // names of the parameters that differ in the question
bool tone_memory_is_different(const tModellerParameter* param, float first, float second);

// writes one preset to the flash, for use by the control task
esp_err_t tone_memory_save(uint16_t preset);
