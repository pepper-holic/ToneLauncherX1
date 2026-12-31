#pragma once

#include <stddef.h>
#include <stdint.h>

// popup to choose one of the setlists. Calls on_chosen for another one
void display_setlists_open(void (*on_chosen)(void));

// its number and name
void display_setlists_get_name(uint8_t list, char* text, size_t size);
