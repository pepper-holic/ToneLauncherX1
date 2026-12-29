// The picture of the amp, and what the footswitch does on stage
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "esp_err.h"
#include "control.h"
#include "midi_actions.h"
#include "skin_choice.h"
#include "skin_match.h"
#include "skin_merge.h"
#include "skin_names.h"
#include "skin_order.h"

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
    check((skin_match_name("Fender\xC2\xAE '68 Custom Deluxe Reverb") == AMP_SKIN_FENDERTWIN) && (skin_match_name("MESA/Boogie\xC2\xAE Mark IV\xE2\x84\xA2") == AMP_SKIN_MESAMARKV)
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
    check((skin_match_name("Mesa Mark IIC+") == AMP_SKIN_MESAMARKV) && (skin_match_name("JP-2C Lead") == AMP_SKIN_MESAMARKV)
        && (skin_match_name("Mesa Lonestar") == AMP_SKIN_MESAMARKV) && (skin_match_name("Triple Rectifier") == AMP_SKIN_MESABOOGIEDUAL), "different amps of one brand");
    check((skin_match_name("5150 Mesa 4x12 V30") == AMP_SKIN_5150) && (skin_match_name("SLO100 Bogner cab") == AMP_SKIN_SOLDANO)
        && (skin_match_name("TS9 into Fender") == AMP_SKIN_FENDERTWIN), "the amp is more important than the cabinet and the pedal");
    check((skin_match_name("Fndr Dlx CL Sweet") == AMP_SKIN_FENDERTWIN) && (skin_match_name("Mars 800 DR Bright (Amp)") == AMP_SKIN_JCM), "short names of the TONEX tones");
    check((skin_match_name("Purest Gazoline") == AMP_SKIN_DIEZEL) && (skin_match_name("(PAR) Purest Gazoline (Amp)") == AMP_SKIN_DIEZEL)
        && (skin_match_name("Eagle's Claw") == AMP_SKIN_ENGL) && (skin_match_name("Purest") == AMP_SKIN_TONEXAMPBLACK), "TONEX tones without the amp in their name");
}

static void test_names_of_tonenet(void)
{
    static const struct
    {
        const char* name;
        uint8_t skin;
    } names[] =
    {
        {"TRCK OD50 Clean BAL CAB", AMP_SKIN_TWOROCK}, {"2Rock Trad Clean Mayer Vol 6", AMP_SKIN_TWOROCK},
        {"MTCH PHNX I Crunch2 BAL CAB", AMP_SKIN_MATCHLESS}, {"Bad Cat Cub 111 30 R", AMP_SKIN_MATCHLESS},
        {"BSTAR STJ100 CL B5 M5 T5", AMP_SKIN_BLACKSTAR}, {"ADA MP-1 Crunch", AMP_SKIN_RACK}, {"Plini NDSP", AMP_SKIN_RACK},
        {"MRSH JT45 I Clean BAL CAB", AMP_SKIN_JCM}, {"TJ 68 Purple Plexi 1 4+", AMP_SKIN_JCM}, {"TJ 66 AC30 JMP Clean", AMP_SKIN_AC30},
        {"SLDN SL100 OD Gain BRI CAB2", AMP_SKIN_SOLDANO}, {"CGT SolSlo100 NRL DCL", AMP_SKIN_SOLDANO},
        {"FMAN B100D II Drive BAL2 CAB", AMP_SKIN_FRIEDMANN}, {"HWTT CUT50 JU Crunch BAL CAB", AMP_SKIN_HIWATT},
        {"FNDR TWDLX IN Clean BRI CAB", AMP_SKIN_FENDERTWEEDBIG}, {"FNDR BFDLX VIB Clean BRI CAB", AMP_SKIN_FENDERTWIN},
        {"EV 5050III II Gain BAL CAB", AMP_SKIN_EVH}, {"EV 5050 II Gain BAL CAB", AMP_SKIN_5150},
        {"MES MKIICP LD Lead WRM CAB3", AMP_SKIN_MESAMARKV}, {"MES TREC III Lead BAL 808 CAB2", AMP_SKIN_MESABOOGIEDUAL},
        {"MV Lead MZero", AMP_SKIN_WHITEMODERN}, {"Fender Bassman 300", AMP_SKIN_BA500}, {"Revv Generator 120", AMP_SKIN_TONEXAMPBLACK}, {"Darkglass MT900V2 Clean [yamazo]", AMP_SKIN_DARKGLASS},
        {"Tone Hammer 500: Marked", AMP_SKIN_AGUILAR}, {"Little Mark III", AMP_SKIN_BA500}, {"GK 800RB BW  PUNKSANS", AMP_SKIN_GALLIEN},
    };

    for (size_t index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        check(skin_match_name(names[index].name) == names[index].skin, names[index].name);
    }
}

static void test_typing_errors(void)
{
    check((skin_match_name("Masrhall 1") == AMP_SKIN_JCM) && (skin_match_name("DIZEL lead") == AMP_SKIN_DIEZEL)
        && (skin_match_name("Freidman") == AMP_SKIN_FRIEDMANN) && (skin_match_name("Rectifierr") == AMP_SKIN_MESABOOGIEDUAL), "one wrong letter");
    check((skin_match_name("RectiCrunch") == AMP_SKIN_MESABOOGIEDUAL) && (skin_match_name("BritLead") == AMP_SKIN_JCM), "words that are only separated by a capital letter");
    check((skin_match_name("Double") == AMP_SKIN_TONEXAMPBLACK) && (skin_match_name("Bigger") == AMP_SKIN_TONEXAMPBLACK)
        && (skin_match_name("Winter") == AMP_SKIN_TONEXAMPBLACK), "other words are not an amp");
}

static bool is_pedal(uint8_t skin)
{
    return ((skin >= PEDAL_SKIN_BIGMUFF) && (skin < AMP_SKIN_BOGNER)) || (skin == PEDAL_SKIN_TONEXPEDAL);
}

static void test_unknown_pedals(void)
{
    check((skin_match_name("My Overdrive") == PEDAL_SKIN_TONEXPEDAL) && (skin_match_name("Jrok Dud OD Even") == PEDAL_SKIN_TONEXPEDAL)
        && (skin_match_name("Compressor") == PEDAL_SKIN_TONEXPEDAL), "an unknown pedal gets a plain pedal");
    check((skin_match_name("ABCD Drive BAL CAB") == AMP_SKIN_TONEXAMPBLACK) && (skin_match_name("Marshall Drive") == AMP_SKIN_JCM)
        && (skin_match_name("Fuzz") == PEDAL_SKIN_FUZZRED), "but not a channel of an amp or a known pedal");
}

static void test_merged_skins(void)
{
    bool is_final = true;
    bool is_same_kind = true;

    for (uint8_t skin = 0; skin < SKIN_MAX; skin++)
    {
        uint8_t merged = skin_get_merged(skin);
        is_final &= !skin_is_merged(merged) && !skin_is_merged(skin_get_older(skin) == skin ? merged : skin_get_older(skin));
        is_same_kind &= is_pedal(skin) == is_pedal(merged);
    }
    check(is_final && is_same_kind, "merged pictures lead to one that is still there");

    bool is_listed_once = true;
    bool is_after_amps = true;
    for (uint8_t skin = 0; skin < SKIN_MAX; skin++)
    {
        uint32_t places = 0;
        for (uint32_t index = 0; index < SkinOrderCount; index++)
        {
            places += SkinOrder[index] == skin;
        }
        is_listed_once &= places == (skin_is_merged(skin) ? 0 : 1);
    }
    for (uint32_t index = 1; index < SkinOrderCount; index++)
    {
        is_after_amps &= is_pedal(SkinOrder[index]) || !is_pedal(SkinOrder[index - 1]);
    }
    check(is_listed_once, "each picture is in the list once");
    check(is_after_amps, "the pedals are after the amps");

    for (uint32_t index = 0; index < SkinWordsCount; index++)
    {
        uint32_t first = 0;
        while (strstr(SkinWords[index].words, SkinWords[first].words) == NULL)
        {
            first++;
        }
        check(SkinWords[first].skin == SkinWords[index].skin, SkinWords[index].words);
    }
    for (uint32_t index = 0; index < SkinWordsCount; index++)
    {
        is_final &= !skin_is_merged(SkinWords[index].skin);
    }
    for (uint32_t index = 0; index < SkinNameCount; index++)
    {
        is_final &= !skin_is_merged(SkinNames[index].skin) && ((index == 0) || (SkinNames[index - 1].hash < SkinNames[index].hash));
    }
    check(is_final, "names only lead to these, and the hashes are in order");

    skin_choice_load();
    skin_choice_set("My old choice", AMP_SKIN_JTM);
    check(skin_choice_get("My old choice") == AMP_SKIN_JCM, "a choice from before the merge is kept");
    skin_choice_clear();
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
        skin_choice_set(name, AMP_SKIN_LANEY);
    }
    check((skin_choice_get("Fender Clean") == AMP_SKIN_SUPRO) && (skin_choice_get("Preset 0") == AMP_SKIN_LANEY), "forty choices are kept");
    skin_choice_set("One more", AMP_SKIN_LANEY);
    check(skin_choice_get("Fender Clean") == AMP_SKIN_FENDERTWIN, "then the oldest is forgotten");
    skin_choice_set("One more", SKIN_AUTOMATIC);
    check((skin_choice_get("One more") == AMP_SKIN_TONEXAMPBLACK) && (skin_choice_get("Preset 38") == AMP_SKIN_LANEY), "back to the name");
    skin_choice_clear();
}

int test_skins_and_stage(void)
{
    test_skins();
    test_skin_words();
    test_names_of_tonenet();
    test_typing_errors();
    test_unknown_pedals();
    test_merged_skins();
    test_skin_choice();
    test_stage_buttons();
    return failures;
}
