#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// Where the program crashed. Only the last crash is kept, so it always takes the same space

#define CRASH_DEPTH         12
#define CRASH_REASON_LENGTH 80
#define CRASH_TEXT_LENGTH   320

typedef struct
{
    uint32_t state;
    char build[32];                         // the addresses only mean something for this one
    char reason[CRASH_REASON_LENGTH];
    char task[16];
    uint32_t seconds;                       // since the start
    uint32_t addresses[CRASH_DEPTH];        // the newest call first, 0 after the last one
    uint32_t checksum;
} tCrash;

// call once at startup, after event_log_load. Keeps a crash of the last run, and gets ready for the next one
void crash_record_load(const char* build);
bool crash_record_get_text(char* text, uint16_t length);    // false if there was none
uint16_t crash_record_get_start(void);                      // the start in which it crashed, as in event_log.h

// for crash_catch.c, in the memory that survives a restart
extern tCrash crash_caught;
bool crash_record_is_ready(void);
void crash_record_close(void);
