#pragma once

#include <stdint.h>

// every skin with a picture of its own, in the order of the list
extern const uint8_t SkinOrder[];
extern const uint32_t SkinOrderCount;

// Clean, crunch, high gain, bass and pedals. Each starts in a row of its own
#define SKIN_SECTIONS       5
#define SKIN_COLUMNS        4

// place in SkinOrder. SKIN_SECTIONS gives the end
uint32_t skin_section_start(uint32_t section);
uint32_t skin_section_of(uint32_t position);

// rows of all sections before this one. SKIN_SECTIONS gives the number of all rows
uint32_t skin_section_first_row(uint32_t section);
