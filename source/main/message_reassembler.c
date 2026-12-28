#include <stdbool.h>
#include <string.h>
#include "message_reassembler.h"

#define FRAME_MARKER    0x7E

// returns the index after the next marker, or 0 if there is none
static uint16_t find_marker_end(const uint8_t* data, uint16_t from, uint16_t length)
{
    for (uint16_t index = from; index < length; index++)
    {
        if (data[index] == FRAME_MARKER)
        {
            return index + 1;
        }
    }

    return 0;
}

static void store_partial(tMessageReassembler* reassembler, const uint8_t* data, uint16_t length)
{
    if (length > (reassembler->capacity - reassembler->partial_length))
    {
        // can't be a valid message, drop it
        reassembler->partial_length = 0;
        return;
    }

    memcpy(&reassembler->partial[reassembler->partial_length], data, length);
    reassembler->partial_length += length;
}

void message_reassembler_init(tMessageReassembler* reassembler, uint8_t* buffer, uint16_t capacity)
{
    reassembler->partial = buffer;
    reassembler->capacity = capacity;
    reassembler->partial_length = 0;
}

void message_reassembler_feed(tMessageReassembler* reassembler, uint8_t* data, uint16_t length, message_handler_t handler)
{
    uint16_t position = 0;

    if (length == 0)
    {
        return;
    }

    // a marker followed by content is a new message, so the rest of the old one never arrived
    bool starts_new_message = (length > 1) && (data[0] == FRAME_MARKER) && (data[1] != FRAME_MARKER);
    if (starts_new_message)
    {
        reassembler->partial_length = 0;
    }

    if (reassembler->partial_length > 0)
    {
        uint16_t end = find_marker_end(data, 0, length);
        store_partial(reassembler, data, (end != 0) ? end : length);

        if (end == 0)
        {
            return;
        }

        if (reassembler->partial_length > 0)
        {
            handler(reassembler->partial, reassembler->partial_length);
        }
        reassembler->partial_length = 0;
        position = end;
    }

    while (position < length)
    {
        if (data[position] != FRAME_MARKER)
        {
            // not the start of a message
            position++;
            continue;
        }

        uint16_t end = find_marker_end(data, position + 1, length);
        if (end == 0)
        {
            store_partial(reassembler, &data[position], length - position);
            return;
        }

        if (end == (position + 2))
        {
            // two markers in a row: the second one starts the message
            position++;
            continue;
        }

        handler(&data[position], end - position);
        position = end;
    }
}
