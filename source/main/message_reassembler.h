#ifndef _MESSAGE_REASSEMBLER_H
#define _MESSAGE_REASSEMBLER_H

#include <stdint.h>

// Rebuilds 0x7E framed messages from USB data. A message can be split over several transfers,
// and a transfer can hold several messages.
typedef struct
{
    uint8_t* partial;           // start of a message that is still incomplete
    uint16_t capacity;
    uint16_t partial_length;
} tMessageReassembler;

typedef void (*message_handler_t)(uint8_t* message, uint16_t length);

void message_reassembler_init(tMessageReassembler* reassembler, uint8_t* buffer, uint16_t capacity);
void message_reassembler_feed(tMessageReassembler* reassembler, uint8_t* data, uint16_t length, message_handler_t handler);

#endif
