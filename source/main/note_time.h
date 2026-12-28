#ifndef _NOTE_TIME_H
#define _NOTE_TIME_H

#include <stdint.h>

// Length of a note in msec. The notes are in the order of the pedal: 1/32, 1/32 dotted, 1/32 triplet, 1/16 ... 1/1 triplet
uint32_t note_time_get_ms(uint32_t note, uint32_t bpm);

#endif
