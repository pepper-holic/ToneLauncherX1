/*
 Frequency response of the EQ, for the graph.

 From the manual: Bass and Treble are shelves, Mid is a bell, with these frequencies and Q.
 Not published, and assumed here: the largest boost, the slope of the shelves, and the exact filters
 (these are the analog models of the Audio EQ Cookbook by Robert Bristow-Johnson).
*/
#include <math.h>
#include "eq_curve.h"

#define FLAT_KNOB               5.0f
#define MAX_BOOST_DB            12.0f
#define SHELF_Q                 0.7071f     // steepest slope without a hump

float eq_curve_knob_to_db(float knob)
{
    return (knob - FLAT_KNOB) / FLAT_KNOB * MAX_BOOST_DB;
}

float eq_curve_db_to_knob(float db)
{
    return db / MAX_BOOST_DB * FLAT_KNOB + FLAT_KNOB;
}

static float to_db(float up_real, float up_imaginary, float down_real, float down_imaginary)
{
    return 10.0f * log10f((up_real * up_real + up_imaginary * up_imaginary)
        / (down_real * down_real + down_imaginary * down_imaginary));
}

// "ratio" is the frequency divided by the one of the band
static float get_low_shelf(float db, float ratio)
{
    float a = powf(10.0f, db / 40.0f);
    float width = sqrtf(a) / SHELF_Q * ratio;
    float square = ratio * ratio;

    return 20.0f * log10f(a) + to_db(a - square, width, 1.0f - a * square, width);
}

static float get_bell(float db, float q, float ratio)
{
    float a = powf(10.0f, db / 40.0f);
    float rest = 1.0f - ratio * ratio;

    return to_db(rest, ratio * a / q, rest, ratio / (a * q));
}

float eq_curve_get_gain(const tEqSettings* settings, float frequency)
{
    // a high shelf is a low shelf seen in a mirror
    return get_low_shelf(eq_curve_knob_to_db(settings->bass), frequency / settings->bass_freq)
        + get_bell(eq_curve_knob_to_db(settings->mid), settings->mid_q, frequency / settings->mid_freq)
        + get_low_shelf(eq_curve_knob_to_db(settings->treble), settings->treble_freq / frequency);
}
