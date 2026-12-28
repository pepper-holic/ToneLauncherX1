#include "tap_tempo.h"

#define MIN_BEAT_MS         250         // 240 BPM
#define MAX_BEAT_MS         1500        // 40 BPM
#define MAX_BEATS           8
#define CHANGE_DIVIDER      5           // a beat that differs by a fifth is a new tempo
#define MS_PER_MINUTE       60000.0f

static void start(tTapTempo* tempo, uint32_t time_ms)
{
    tempo->first_time = time_ms;
    tempo->last_time = time_ms;
    tempo->beats = 0;
    tempo->has_tap = true;
}

bool tap_tempo_add(tTapTempo* tempo, uint32_t time_ms, float* bpm)
{
    uint32_t beat = time_ms - tempo->last_time;

    if (!tempo->has_tap || (beat > MAX_BEAT_MS))
    {
        start(tempo, time_ms);
        return false;
    }
    if (beat < MIN_BEAT_MS)
    {
        start(tempo, time_ms);
        *bpm = MS_PER_MINUTE / MIN_BEAT_MS;
        return true;
    }

    if (tempo->beats > 0)
    {
        uint32_t average = (tempo->last_time - tempo->first_time) / tempo->beats;
        uint32_t difference = (beat > average) ? (beat - average) : (average - beat);

        if (difference > average / CHANGE_DIVIDER)
        {
            start(tempo, tempo->last_time);
        }
        else if (tempo->beats == MAX_BEATS)
        {
            tempo->first_time += average;
            tempo->beats--;
        }
    }

    tempo->last_time = time_ms;
    tempo->beats++;
    *bpm = MS_PER_MINUTE * tempo->beats / (time_ms - tempo->first_time);
    return true;
}
