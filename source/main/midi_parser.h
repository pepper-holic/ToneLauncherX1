#ifndef _MIDI_PARSER_H
#define _MIDI_PARSER_H

#include <stdbool.h>
#include <stdint.h>

// Finds the program and control changes in MIDI data. Everything else is skipped
typedef void (*midi_program_handler_t)(uint8_t channel, uint8_t program, void* arg);
typedef void (*midi_control_handler_t)(uint8_t channel, uint8_t number, uint8_t value, void* arg);

typedef struct
{
    uint8_t status;             // 0 if data bytes have no meaning
    uint8_t first;
    bool has_first;
} tMidiParser;

typedef struct
{
    midi_program_handler_t on_program;
    midi_control_handler_t on_control;
    void* arg;
} tMidiHandlers;

// a cable: a message can start in one call and end in a later one
void midi_parser_feed(tMidiParser* parser, const uint8_t* data, uint16_t length, const tMidiHandlers* handlers);

// one Bluetooth packet, with a header and timestamps. Data without a header is taken too
void midi_parser_feed_packet(const uint8_t* data, uint16_t length, const tMidiHandlers* handlers);

#endif
