#pragma once
#include <stdbool.h>
#include <stdint.h>

// the pedal of usb_tests.c, that has preset 3
typedef struct
{
    void (*send_state)(uint8_t preset);
    void (*send_preset)(uint8_t preset, float first_value);
    void (*run)(int passes);
    void (*check)(bool passed, const char* name);
} tSongTools;

void test_songs(const tSongTools* pedal);
