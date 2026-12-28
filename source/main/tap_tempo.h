#ifndef _TAP_TEMPO_H
#define _TAP_TEMPO_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint32_t first_time;
    uint32_t last_time;
    uint32_t beats;             // between the first and the last tap
    bool has_tap;
} tTapTempo;

// Returns true when there is a tempo. It is the average of the taps, until the speed clearly changes
bool tap_tempo_add(tTapTempo* tempo, uint32_t time_ms, float* bpm);

#endif
