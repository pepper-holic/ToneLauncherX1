#include <string.h>
#include "freertos/FreeRTOS.h"
#include "control.h"
#include "tonex_params.h"
#include "usb_commands.h"

// each parameter once, and room for the others
#define MAX_COMMANDS    (TONEX_GLOBAL_LAST + 32)

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static tUSBMessage Commands[MAX_COMMANDS];              // ring
static uint16_t First;
static uint16_t Count;

static tUSBMessage* get(uint16_t position)
{
    return &Commands[(First + position) % MAX_COMMANDS];
}

// One that the new command makes needless. Nothing may move past another kind of command:
// a value before a preset change belongs to the preset before
static tUSBMessage* find_replaced(const tUSBMessage* command)
{
    for (uint16_t position = Count; position > 0; position--)
    {
        tUSBMessage* waiting = get(position - 1);

        if (waiting->Command != command->Command)
        {
            return NULL;
        }
        if ((command->Command == USB_COMMAND_SET_PRESET)
            || ((command->Command == USB_COMMAND_MODIFY_PARAMETER) && (waiting->Payload == command->Payload)))
        {
            return waiting;
        }
    }
    return NULL;
}

// The source decides which tempo is changed, so these two have to stay in the order they came
static bool needs_order(const tUSBMessage* command)
{
    return (command->Command == USB_COMMAND_MODIFY_PARAMETER)
        && ((command->Payload == TONEX_GLOBAL_BPM) || (command->Payload == TONEX_GLOBAL_TEMPO_SOURCE));
}

static void move_to_end(tUSBMessage* moved)
{
    bool is_found = false;

    for (uint16_t position = 0; position + 1 < Count; position++)
    {
        is_found |= get(position) == moved;
        if (is_found)
        {
            *get(position) = *get(position + 1);
        }
    }
}

bool usb_commands_add(const tUSBMessage* command)
{
    bool is_added = true;

    portENTER_CRITICAL(&lock);
    tUSBMessage* replaced = find_replaced(command);
    if ((replaced != NULL) && needs_order(command))
    {
        move_to_end(replaced);
        *get(Count - 1) = *command;
    }
    else if (replaced != NULL)
    {
        *replaced = *command;
    }
    else if (Count < MAX_COMMANDS)
    {
        Count++;
        *get(Count - 1) = *command;
    }
    else
    {
        is_added = false;
    }
    portEXIT_CRITICAL(&lock);
    return is_added;
}

bool usb_commands_take(tUSBMessage* command)
{
    bool has_command;

    portENTER_CRITICAL(&lock);
    has_command = Count > 0;
    if (has_command)
    {
        *command = *get(0);
        First = (First + 1) % MAX_COMMANDS;
        Count--;
    }
    portEXIT_CRITICAL(&lock);
    return has_command;
}

uint16_t usb_commands_waiting(void)
{
    portENTER_CRITICAL(&lock);
    uint16_t count = Count;
    portEXIT_CRITICAL(&lock);
    return count;
}

void usb_commands_clear_values(void)
{
    portENTER_CRITICAL(&lock);
    uint16_t kept = 0;
    for (uint16_t position = 0; position < Count; position++)
    {
        if (get(position)->Command != USB_COMMAND_MODIFY_PARAMETER)
        {
            *get(kept) = *get(position);
            kept++;
        }
    }
    Count = kept;
    portEXIT_CRITICAL(&lock);
}

void usb_commands_clear(void)
{
    portENTER_CRITICAL(&lock);
    Count = 0;
    portEXIT_CRITICAL(&lock);
}
