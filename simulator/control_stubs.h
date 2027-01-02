#pragma once
#include <stdbool.h>
#include <stdint.h>

#define FAKE_NO_PRESET  0xFFFF

// what the control task and the inputs have asked the rest of the firmware for
typedef struct
{
    uint32_t time_ms;
    int locks;
    uint32_t lock_errors;
    uint32_t lost_messages;         // sent without waiting, while the queue was full
    uint32_t restarts;
    uint32_t bonds_deleted;
    uint16_t preset;                // the last one that was asked for
    uint32_t preset_requests;
    uint16_t ab_slots;
    int scene;
    uint32_t songs;
    uint16_t song_preset;
    uint8_t song_scene;
    uint8_t song_bpm;
    uint8_t song_boost;
    uint16_t param;                 // the last one that was changed
    float value;
    uint32_t param_changes;
    uint32_t bad_values;            // out of the range of the pedal
    uint16_t label;
    uint16_t bank;
    char description[200];
    char toast[80];
    uint16_t switches;              // of the expander, 1 is pressed
    uint8_t onboard;
    uint8_t failed_inputs;          // of the board, that can't be read
    bool is_locked;                 // the values are in use elsewhere for too long
    bool is_performance;
} tFakeSystem;

extern tFakeSystem fake_system;
extern bool fake_nvs_fails;
extern int fake_heap_blocks;

void fake_nvs_clear(void);
bool control_step(void);
void control_drain(void);           // lets the control task handle all messages
void check(bool passed, const char* name);

void start_fresh(void);             // an empty board
void restart_board(void);           // keeps what was stored

void test_inputs(void);
void test_web_backups(void);
void test_memory(void);
void test_files(void);
