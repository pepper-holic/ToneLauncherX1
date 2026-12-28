#include "note_time.h"

#define MSEC_PER_MINUTE         60000
#define BEATS_PER_BAR           4
#define KINDS                   3           // straight, dotted, triplet
#define LONGEST_NOTE            5           // 1/1, after 1/32, 1/16, 1/8, 1/4 and 1/2

uint32_t note_time_get_ms(uint32_t note, uint32_t bpm)
{
    uint32_t length = note / KINDS;

    if ((bpm == 0) || (length > LONGEST_NOTE))
    {
        return 0;
    }

    uint32_t straight = MSEC_PER_MINUTE * BEATS_PER_BAR / bpm >> (LONGEST_NOTE - length);
    uint32_t times[KINDS] = {straight, straight * 3 / 2, straight * 2 / 3};
    return times[note % KINDS];
}
