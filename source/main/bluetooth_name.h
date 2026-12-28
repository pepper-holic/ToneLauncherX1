#pragma once

#include <stdbool.h>
#include <stdint.h>

// "name" comes from a Bluetooth advertisement: not terminated, sometimes empty or filled up with zeros
bool bluetooth_name_is(const uint8_t* name, uint8_t length, const char* wanted);
