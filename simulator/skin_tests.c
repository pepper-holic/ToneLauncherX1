// The picture of the amp, and what the footswitch does on stage
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "esp_err.h"
#include "control.h"
#include "midi_actions.h"
#include "skin_choice.h"
#include "skin_match.h"

static int failures;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static bool does_on_stage(uint8_t program, uint8_t target, uint8_t control, uint8_t value)
{
    uint8_t got_control;
    uint8_t got_value;

    return midi_action_get(midi_action_on_stage(program, target), false, &got_control, &got_value) && (got_control == control) && (got_value == value);
}

static void test_stage_buttons(void)
{
    check(does_on_stage(0, 0, 97, 0) && does_on_stage(1, 1, 97, 1) && does_on_stage(2, 2, 97, 2) && does_on_stage(3, 3, 96, 127),
        "on stage, the four buttons are the scenes and the boost");
    check(does_on_stage(4, 4, 97, 0) && does_on_stage(7, 7, 96, 127), "in the next bank too");
    check(does_on_stage(0, MIDI_ACTION_FIRST + 1, 87, 0), "a chosen function stays");

    uint8_t control;
    uint8_t value;
    check(midi_action_get(midi_action_of_bank_change(2, 5), false, &control, &value) && (control == 86), "A+B is the previous preset");
    check(midi_action_get(midi_action_of_bank_change(3, 5), false, &control, &value) && (control == 87), "C+D is the next preset");
    check((midi_action_of_bank_change(3, 127) == 0) && (midi_action_of_bank_change(4, 5) == 0) && !midi_action_get(0, false, &control, &value),
        "other controls are not");
}

static void test_skins(void)
{
    check((skin_match_name("Fender\xC2\xAE '68 Custom Deluxe Reverb") == AMP_SKIN_SILVERFACE) && (skin_match_name("MESA/Boogie\xC2\xAE Mark IV\xE2\x84\xA2") == AMP_SKIN_MESAMARKV)
        && (skin_match_name("AC-30 Clean") == AMP_SKIN_AC30) && (skin_match_name("EVH 5150") == AMP_SKIN_EVH), "the picture fits to the amp in the name");
    check((skin_match_name("jcm800_crunch") == AMP_SKIN_JCM) && (skin_match_name("5150III Lead") == AMP_SKIN_EVH) && (skin_match_name("Vox AC30TB") == AMP_SKIN_AC30)
        && (skin_match_name("TS9 Boost") == PEDAL_SKIN_IBANEZGREEN), "also without spaces");
    check((skin_match_name("Vibrato Clean") == AMP_SKIN_TONEXAMPBLACK) && (skin_match_name("") == AMP_SKIN_TONEXAMPBLACK)
        && (skin_match_name("WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW") == AMP_SKIN_TONEXAMPBLACK), "other names get a plain box");
}

static void test_skin_words(void)
{
    check((skin_match_name("Bogner \xC3\x9C" "berschall") == AMP_SKIN_BOGNER) && (skin_match_name("Kraken VX Gain 2") == AMP_SKIN_VICTORY)
        && (skin_match_name("VH4 Ch3") == AMP_SKIN_DIEZEL) && (skin_match_name("Herbert Lead") == AMP_SKIN_DIEZEL), "more brands and models");
    check((skin_match_name("Mesa Mark IIC+") == AMP_SKIN_MESAMARKWOOD) && (skin_match_name("JP-2C Lead") == AMP_SKIN_MESAMARKV)
        && (skin_match_name("Mesa Lonestar") == AMP_SKIN_LONESTAR) && (skin_match_name("Triple Rectifier") == AMP_SKIN_MESABOOGIEDUAL), "different amps of one brand");
    check((skin_match_name("5150 Mesa 4x12 V30") == AMP_SKIN_5150) && (skin_match_name("SLO100 Bogner cab") == AMP_SKIN_SOLDANO)
        && (skin_match_name("TS9 into Fender") == AMP_SKIN_FENDERTWIN), "the amp is more important than the cabinet and the pedal");
    check((skin_match_name("Fndr Dlx CL Sweet") == AMP_SKIN_FENDERTWIN) && (skin_match_name("Mars 800 DR Bright (Amp)") == AMP_SKIN_JCM), "short names of the TONEX tones");
    check((skin_match_name("Purest Gazoline") == AMP_SKIN_DIEZEL) && (skin_match_name("(PAR) Purest Gazoline (Amp)") == AMP_SKIN_DIEZEL)
        && (skin_match_name("Eagle's Claw") == AMP_SKIN_ENGL) && (skin_match_name("Purest") == AMP_SKIN_TONEXAMPBLACK), "TONEX tones without the amp in their name");
}

static void test_skin_choice(void)
{
    char name[MAX_PRESET_NAME_LENGTH];

    skin_choice_load();
    check(skin_choice_get("Fender Clean") == AMP_SKIN_FENDERTWIN, "without a choice, the picture fits the name");
    skin_choice_set("Fender Clean", AMP_SKIN_SUPRO);
    skin_choice_save();
    skin_choice_load();
    check((skin_choice_get("Fender Clean") == AMP_SKIN_SUPRO) && (skin_choice_get("Fender Lead") == AMP_SKIN_FENDERTWIN), "a chosen picture belongs to its name");
    for (int index = 0; index < 39; index++)
    {
        snprintf(name, sizeof(name), "Preset %d", index);
        skin_choice_set(name, AMP_SKIN_JTM);
    }
    check((skin_choice_get("Fender Clean") == AMP_SKIN_SUPRO) && (skin_choice_get("Preset 0") == AMP_SKIN_JTM), "forty choices are kept");
    skin_choice_set("One more", AMP_SKIN_JTM);
    check(skin_choice_get("Fender Clean") == AMP_SKIN_FENDERTWIN, "then the oldest is forgotten");
    skin_choice_set("One more", SKIN_AUTOMATIC);
    check((skin_choice_get("One more") == AMP_SKIN_TONEXAMPBLACK) && (skin_choice_get("Preset 38") == AMP_SKIN_JTM), "back to the name");
    skin_choice_clear();
}

int test_skins_and_stage(void)
{
    test_skins();
    test_skin_words();
    test_skin_choice();
    test_stage_buttons();
    return failures;
}
