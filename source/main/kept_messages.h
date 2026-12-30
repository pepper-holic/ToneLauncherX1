#ifndef _KEPT_MESSAGES_H
#define _KEPT_MESSAGES_H

#include <stdbool.h>
#include <stdint.h>

// Messages for a task whose queue is full, when the sender can't wait. A newer one replaces the one that says the same.
// Thread safe
typedef bool (*tKeptMessageSame)(const void* first, const void* second);

typedef struct
{
    uint8_t* items;
    uint16_t size;
    uint16_t capacity;
    uint16_t count;
    tKeptMessageSame is_same;
} tKeptMessages;

bool kept_messages_init(tKeptMessages* list, uint16_t size, uint16_t capacity, tKeptMessageSame is_same);
bool kept_messages_add(tKeptMessages* list, const void* message);       // false if there is no room
void kept_messages_forget(tKeptMessages* list, const void* message);    // a newer one is on its way
bool kept_messages_take(tKeptMessages* list, void* message);            // the oldest one

#endif
