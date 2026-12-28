#pragma once

#include <stdint.h>

typedef enum
{
    RESTART_NORMAL,
    RESTART_POWER,              // the voltage was too low
    RESTART_ERROR               // the program crashed or stopped
} tRestartReason;

tRestartReason restart_reason_get(void);
uint8_t restart_reason_get_code(void);      // esp_reset_reason_t, tells a crash (4) from a hang (5 to 7)
