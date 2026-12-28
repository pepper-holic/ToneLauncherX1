// Tempo, the curve of the EQ, and where the microphones are drawn
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "eq_curve.h"
#include "mic_perspective.h"
#include "note_time.h"
#include "tap_tempo.h"

static int failures;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static float tap(const uint32_t* times, int count)
{
    tTapTempo tempo = {0};
    float bpm = 0;

    for (int index = 0; index < count; index++)
    {
        tap_tempo_add(&tempo, times[index], &bpm);
    }
    return bpm;
}

#define TAP(...) tap((const uint32_t[]){__VA_ARGS__}, sizeof((const uint32_t[]){__VA_ARGS__}) / sizeof(uint32_t))

static void test_tap_tempo(void)
{
    check(TAP(5000) == 0, "one tap is no tempo");
    check(TAP(5000, 5500) == 120, "two taps");
    check(TAP(5000, 5520, 5980, 6500) == 120, "uneven taps are averaged");
    check(TAP(5000, 5500, 6000, 7000, 8000) == 60, "a new tempo doesn't mix with the old one");
    check(TAP(5000, 5500, 9000) == 120, "a pause starts again");
    check(TAP(5000, 5100) == 240, "stops at the maximum");
    check(TAP(0xFFFFFF00u, 0xF4u) == 120, "the clock may start again at zero");

    tTapTempo tempo = {0};
    float bpm = 0;
    for (uint32_t beat = 0; beat < 100; beat++)
    {
        tap_tempo_add(&tempo, 5000 + beat * 400, &bpm);
    }
    check(bpm == 150, "many taps");
}

static bool is_near(float value, float expected)
{
    return (value > expected - 0.1f) && (value < expected + 0.1f);
}

static void test_eq_curve(void)
{
    tEqSettings flat = {5, 300, 5, 0.7f, 750, 5, 1900};
    tEqSettings bass = flat;
    tEqSettings mid = flat;
    tEqSettings treble = flat;

    check(is_near(eq_curve_get_gain(&flat, 100), 0) && is_near(eq_curve_get_gain(&flat, 5000), 0), "EQ at 5 is flat");
    bass.bass = 10;
    check(is_near(eq_curve_get_gain(&bass, bass.bass_freq), eq_curve_knob_to_db(bass.bass) / 2), "a shelf has half of its gain at its frequency");
    check(is_near(eq_curve_get_gain(&bass, 5), 12) && is_near(eq_curve_get_gain(&bass, 300), 6) && is_near(eq_curve_get_gain(&bass, 15000), 0), "Bass is a low shelf");
    treble.treble = 0;
    check(is_near(eq_curve_get_gain(&treble, 100000), -12) && is_near(eq_curve_get_gain(&treble, 1900), -6) && is_near(eq_curve_get_gain(&treble, 40), 0), "Treble is a high shelf");
    mid.mid = 10;
    check(is_near(eq_curve_get_gain(&mid, 750), 12) && is_near(eq_curve_get_gain(&mid, 5), 0), "Mid is a bell");
    float wide = eq_curve_get_gain(&mid, 1500);
    mid.mid_q = 3;
    check(eq_curve_get_gain(&mid, 1500) < wide, "a higher Q is narrower");
    check(is_near(eq_curve_db_to_knob(eq_curve_knob_to_db(7.3f)), 7.3f), "knob and dB");
}

static void test_mic_perspective(void)
{
    bool is_same = true;

    for (int step = 0; step <= 100; step++)
    {
        float x;
        float z;
        tMicPoint point = mic_perspective_project(mic_perspective_get_place(step / 10.0f, 10.0f - step / 10.0f, 0));
        mic_perspective_unproject(point.x, point.y, &x, &z);
        is_same = is_same && (fabsf(x - step / 10.0f) < 0.01f) && (fabsf(z - (10.0f - step / 10.0f)) < 0.01f);
    }
    check(is_same, "a mic is where the finger is");

    float x;
    float z;
    tMicPoint inside = mic_perspective_project((tVector){-3, 0, -3});
    mic_perspective_unproject(inside.x, inside.y, &x, &z);
    check((x == 0) && (z == 0), "a mic stays out of the speaker");
    tMicPoint outside = mic_perspective_project(mic_perspective_get_place(14, 15, 0));
    mic_perspective_unproject(outside.x, outside.y, &x, &z);
    check((x == 10) && (z == 10), "a mic stays in the range");
    tMicPoint near = mic_perspective_project(mic_perspective_get_place(0, 0, 0));
    mic_perspective_unproject(near.x - 200, near.y, &x, &z);
    check((x == 0) && (z > 4), "a finger that goes left out of the grid moves the mic along its edge");
    mic_perspective_unproject(-1000, 340, &x, &z);
    check((x == 0) && (z == 10), "far to the left is the left corner");
    check(mic_perspective_project((tVector){5, 0, 10}).unit > mic_perspective_project((tVector){5, 0, 0}).unit, "a far mic is nearer to the viewer");
}

static void test_note_time(void)
{
    check(note_time_get_ms(9, 120) == 500, "1/4 at 120 BPM");
    check(note_time_get_ms(10, 120) == 750, "1/4 dotted");
    check(note_time_get_ms(8, 120) == 166, "1/8 triplet");
    check((note_time_get_ms(0, 120) == 62) && (note_time_get_ms(15, 120) == 2000), "shortest and longest note");
    check((note_time_get_ms(9, 0) == 0) && (note_time_get_ms(18, 120) == 0), "wrong notes have no time");
}

int test_math(void)
{
    test_note_time();
    test_mic_perspective();
    test_eq_curve();
    test_tap_tempo();
    return failures;
}
