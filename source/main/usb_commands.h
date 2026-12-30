#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "usb_comms.h"

// Commands that wait to be sent to the pedal. Thread safe, and nothing waits here for the pedal.
// Values of one parameter replace each other, so the last one always gets there

bool usb_commands_add(const tUSBMessage* command);      // false if it is full
bool usb_commands_take(tUSBMessage* command);           // the oldest one. False if there is none
uint16_t usb_commands_waiting(void);
void usb_commands_clear(void);
void usb_commands_clear_values(void);                   // only those of parameters
