#pragma once

#include <stdint.h>

typedef struct
{
    uint32_t internal_least;        // bytes, the least there was since the start
    uint32_t internal_block;        // the largest piece now
    uint32_t external_least;
    uint32_t stack_least;           // of the task that came closest to its limit
    char task[16];
} tMemoryStatus;

void memory_status_get(tMemoryStatus* status);
