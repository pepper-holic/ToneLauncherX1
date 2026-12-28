#include <stddef.h>
#include "midi_parser.h"

#define STATUS_BIT          0x80
#define FIRST_SYSTEM        0xF0
#define FIRST_REAL_TIME     0xF8            // clock and others, allowed between any two bytes
#define PROGRAM_CHANGE      0xC0
#define CONTROL_CHANGE      0xB0
#define CHANNEL_PRESSURE    0xD0

static void feed_status(tMidiParser* parser, uint8_t status)
{
    if (status >= FIRST_REAL_TIME)
    {
        return;
    }
    parser->status = (status < FIRST_SYSTEM) ? status : 0;
    parser->has_first = false;
}

static void feed_data(tMidiParser* parser, uint8_t value, const tMidiHandlers* handlers)
{
    uint8_t command = parser->status & 0xF0;
    uint8_t channel = parser->status & 0x0F;

    if ((parser->status == 0) || (command == CHANNEL_PRESSURE))
    {
        return;
    }
    if (command == PROGRAM_CHANGE)
    {
        handlers->on_program(channel, value, handlers->arg);
        return;
    }
    if (!parser->has_first)
    {
        parser->first = value;
        parser->has_first = true;
        return;
    }

    // the status stays, more of the same can follow without it
    parser->has_first = false;
    if (command == CONTROL_CHANGE)
    {
        handlers->on_control(channel, parser->first, value, handlers->arg);
    }
}

void midi_parser_feed(tMidiParser* parser, const uint8_t* data, uint16_t length, const tMidiHandlers* handlers)
{
    for (uint16_t index = 0; index < length; index++)
    {
        if (data[index] & STATUS_BIT)
        {
            feed_status(parser, data[index]);
        }
        else
        {
            feed_data(parser, data[index], handlers);
        }
    }
}

void midi_parser_feed_packet(const uint8_t* data, uint16_t length, const tMidiHandlers* handlers)
{
    tMidiParser parser = {0};
    bool is_after_timestamp = false;

    // the header is 0b10xxxxxx, followed by a timestamp or, for the rest of a long message, by data
    if ((length < 2) || ((data[0] & 0xC0) != STATUS_BIT) || !(data[1] & STATUS_BIT))
    {
        midi_parser_feed(&parser, data, length, handlers);
        return;
    }

    for (uint16_t index = 1; index < length; index++)
    {
        bool is_timestamp = (data[index] & STATUS_BIT) && !is_after_timestamp;

        if (!is_timestamp)
        {
            midi_parser_feed(&parser, &data[index], 1, handlers);
        }
        is_after_timestamp = is_timestamp;
    }
}
