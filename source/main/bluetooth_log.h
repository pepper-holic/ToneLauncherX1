#pragma once

#include <stdint.h>

// Why a footswitch could not be connected and how long the search took, for the event log. Only takes notes

// The numbers are stored and shown on the web page: only add at the end
typedef enum
{
    BLUETOOTH_STEP_OPEN = 1,        // found, but no connection
    BLUETOOTH_STEP_MTU,
    BLUETOOTH_STEP_SERVICES,
    BLUETOOTH_STEP_NO_MIDI,
    BLUETOOTH_STEP_NOTIFY,
    BLUETOOTH_STEP_DESCRIPTOR,
    BLUETOOTH_STEP_WRITE,
    BLUETOOTH_STEP_DISCONNECTED,    // by the footswitch or the radio, before it was ready
    BLUETOOTH_STEP_TIMEOUT
} tBluetoothStep;

// now is in seconds since the start. The first search begins with the start
void bluetooth_log_found(uint32_t now);
void bluetooth_log_failed(tBluetoothStep step, uint32_t reason, uint32_t now);    // only the first failure of a try counts
void bluetooth_log_ready(void);
void bluetooth_log_disconnected(uint32_t reason, uint32_t now);
