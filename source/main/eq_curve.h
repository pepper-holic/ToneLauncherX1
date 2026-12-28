#ifndef _EQ_CURVE_H
#define _EQ_CURVE_H

// 0 to 10 for the knobs, 5 is flat. Frequencies in Hz
typedef struct
{
    float bass;
    float bass_freq;
    float mid;
    float mid_q;
    float mid_freq;
    float treble;
    float treble_freq;
} tEqSettings;

float eq_curve_knob_to_db(float knob);
float eq_curve_db_to_knob(float db);

// gain of all three bands together, in dB
float eq_curve_get_gain(const tEqSettings* settings, float frequency);

#endif
