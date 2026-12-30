#pragma once

#include <stdint.h>
#include "esp_err.h"

// What went wrong or was different than expected, for the web page. Survives a restart

// The numbers are stored and used by web/events.js: only add at the end
typedef enum
{
    LOG_NONE,
    LOG_RESTART_POWER,
    LOG_RESTART_ERROR,
    LOG_SAVE_FAILED,
    LOG_TONE_DIFFERENT,         // these up to LOG_SCENES_CLEARED have the preset as value
    LOG_PRESET_REPLACED,
    LOG_PEDAL_TONE_USED,
    LOG_CONTROLLER_TONE_USED,
    LOG_SCENES_CHANGED,
    LOG_SCENES_CLEARED,
    LOG_BOOST_LEFT_ON,
    LOG_PEDAL_LOST,
    LOG_BLUETOOTH_LOST,
    LOG_BLUETOOTH_FAILED,       // value and detail as in bluetooth_log.c
    LOG_BLUETOOTH_SEARCHED,
    LOG_TYPE_COUNT
} tLogType;

#define EVENT_LOG_SIZE  200     // 3.2 KB. The oldest ones make room for new ones

typedef struct
{
    uint32_t seconds;           // since the start
    uint16_t start;             // how often the controller was started before, as there is no clock
    uint16_t count;             // of the same event in a row
    uint8_t type;
    uint8_t value;
    uint16_t detail;            // of the last one. 0 in notes from before there was one
} tLogEntry;

// call once at startup, before the other tasks
void event_log_load(void);

// thread safe
void event_log_add(tLogType type, uint8_t value);
void event_log_add_detail(tLogType type, uint8_t value, uint16_t detail);
uint16_t event_log_get_all(tLogEntry* entries);     // newest first, EVENT_LOG_SIZE entries. Returns their number
uint16_t event_log_get_start(void);

// writes to the flash, for use by the control task
esp_err_t event_log_save(void);
