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
        && (skin_match_name("Mesa Lonestar") == AMP_SKIN_LONESTAR) && (skin_match_name("Triple Rectifier") == AMP_SKIN_MESABOOGIEDUAL), "different amps of one brand");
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
        {"Grandmeister 40", AMP_SKIN_HUGHES}, {"Duotone Lead", AMP_SKIN_HUGHES}, {"SFTR Clean", AMP_SKIN_SILVERFACE}, {"MRSH JT45 I Clean BAL CAB", AMP_SKIN_JTM}, {"TJ 68 Purple Plexi 1 4+", AMP_SKIN_JCM}, {"TJ 66 AC30 JMP Clean", AMP_SKIN_AC30},
        {"SLDN SL100 OD Gain BRI CAB2", AMP_SKIN_SOLDANO}, {"CGT SolSlo100 NRL DCL", AMP_SKIN_SOLDANO},
        {"FMAN B100D II Drive BAL2 CAB", AMP_SKIN_FRIEDMANN}, {"HWTT CUT50 JU Crunch BAL CAB", AMP_SKIN_HIWATT},
        {"FNDR TWDLX IN Clean BRI CAB", AMP_SKIN_BASSMAN53}, {"FNDR BFDLX VIB Clean BRI CAB", AMP_SKIN_FENDERTWIN},
        {"EV 5050III II Gain BAL CAB", AMP_SKIN_EVH}, {"EV 5050 II Gain BAL CAB", AMP_SKIN_EVH},
        {"MES MKIICP LD Lead WRM CAB3", AMP_SKIN_MESAMARKWOOD}, {"MES TREC III Lead BAL 808 CAB2", AMP_SKIN_MESABOOGIEDUAL},
        {"MV Lead MZero", AMP_SKIN_MEZZABARBA}, {"Fender Bassman 300", AMP_SKIN_FENDERBASS}, {"Revv Generator 120", AMP_SKIN_REVV}, {"Darkglass MT900V2 Clean [yamazo]", AMP_SKIN_DARKGLASS},
        {"Tone Hammer 500: Marked", AMP_SKIN_AGUILAR}, {"Little Mark III", AMP_SKIN_MARKBASS}, {"Ampeg B15 Clean", AMP_SKIN_AMPEGB15}, {"Ampeg SVT-2 Pro Flt", AMP_SKIN_AMPEGPRO},
        {"Ampg SVCL DR Full", AMP_SKIN_AMPEGCL}, {"Ampeg SVT-VR Clean", AMP_SKIN_AMPEGVR}, {"Ampg SV3 DR Dark", AMP_SKIN_AMPEGPRO}, {"Ampeg SVT", AMP_SKIN_AMPEGCHROME}, {"Orange AD200B Growl", AMP_SKIN_ORANGEBASS}, {"Orange OR120 Crunch", AMP_SKIN_ORANGEOR120}, {"GK 800RB BW  PUNKSANS", AMP_SKIN_GALLIEN},
        {"H100 Clean Alkemy 2", AMP_SKIN_REDSEVEN}, {"H100 Modern+ MC2 (Amp)", AMP_SKIN_REDSEVEN}, {"Egnt SL2 HG Fat", AMP_SKIN_EGNATER}, {"DrZ Wrck HG Gritty", AMP_SKIN_DRZ},
        {"H100 Lead", AMP_SKIN_REDSEVEN}, {"H100 + TS9", AMP_SKIN_REDSEVEN}, {"Marshall H100", AMP_SKIN_JCM}, {"JVM410H 100W", AMP_SKIN_JCM}, {"Hiwatt H100", AMP_SKIN_HIWATT},
        {"5150H 100W", AMP_SKIN_5150}, {"Friedman BE100H 100w", AMP_SKIN_FRIEDMANN}, {"Orange Hybrid 100", AMP_SKIN_ORANGEOR120}, {"RedSeven H100", AMP_SKIN_REDSEVEN},
        {"Z28 Clean", AMP_SKIN_DRZ}, {"MZ38 Crunch", AMP_SKIN_DRZ}, {"JS Zee", AMP_SKIN_DRZ}, {"Zwreck Lead", AMP_SKIN_DRZ}, {"Trainwreck Express", AMP_SKIN_ELEGANTBLUE},
        {"Egnatr Lead", AMP_SKIN_EGNATER}, {"DZ VH4", AMP_SKIN_DIEZEL},
        {"A To Z", AMP_SKIN_DRZ}, {"Orange TH100", AMP_SKIN_ORANGEOR120}, {"Laney GH100L", AMP_SKIN_LANEY},
        {"360 Deal", AMP_SKIN_ACOUSTIC}, {"Trce 250 CL Soft", AMP_SKIN_TRACE}, {"Virtual Reality", AMP_SKIN_AMPEGVR}, {"Muscle Flex", AMP_SKIN_AMPEGB15},
    };

    for (size_t index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        check(skin_match_name(names[index].name) == names[index].skin, names[index].name);
    }
}

static void test_tonenet_catalog(void)
{
    check(skin_match_name("Plattinos MASA 2C+ 808") == AMP_SKIN_MESAMARKWOOD, "808 boost with amp");
    check(skin_match_name("Friedman\u00ae BE-100 Deluxe HBE") == AMP_SKIN_FRIEDMANN, "brand and model");
    check(skin_match_name("Friedman BE100 Deluxe HBE") == AMP_SKIN_FRIEDMANN, "normalized model");
    check(skin_match_name("JHS 808 Stock") == PEDAL_SKIN_IBANEZGREEN, "808 without amp");
    check(skin_match_name("TS808") == PEDAL_SKIN_IBANEZGREEN, "explicit pedal");
    check((skin_match_name("SDS M15 LD1") == AMP_SKIN_PRS) && (skin_match_name("SDS M15 CLN") == AMP_SKIN_PRS), "SDS writes M15 for the PRS MT15");
    check(skin_match_name("UR Vintage creamy VOX AC 30") == AMP_SKIN_AC30, "merged AC30 variant");
    // ToneNET rows 59 and 78 specify Mark Wood and EVH. Other titles still use model rules.
    check((skin_match_name("EV 5050 II Gain Test") == AMP_SKIN_5150)
        && (skin_match_name("MES MKIICP LD Lead Test") == AMP_SKIN_MESAMARKV), "model rules outside the catalog");
    check((skin_match_name("Perfect Marshall") == AMP_SKIN_FRIEDMANN)
        && (skin_match_name("perfect marshall") == AMP_SKIN_FRIEDMANN)
        && (skin_match_name("PERFECTMARSHALL") == AMP_SKIN_FRIEDMANN)
        && (skin_match_name("Perfect-Marshall") == AMP_SKIN_FRIEDMANN)
        && (skin_match_name("  Perfect   Marshall! ") == AMP_SKIN_FRIEDMANN)
        && (skin_match_name("Perfect\u2122 Marshall\u00ae") == AMP_SKIN_FRIEDMANN),
        "ToneNET ignores case, spacing and punctuation");
    check((skin_match_name("Perfect Marshall 2") == AMP_SKIN_JCM)
        && (skin_match_name("Perfect Marshall\ud55c\uae00") == AMP_SKIN_JCM),
        "ToneNET retains digits and non-Latin letters");
    check((skin_match_name("Perfect Marshall                 ") == AMP_SKIN_FRIEDMANN)
        && (skin_match_name("Perfect Marshall                  ") == AMP_SKIN_JCM),
        "ToneNET checks the 33-byte limit before removing spaces");
    check((skin_match_name("Krank Rev 1") == AMP_SKIN_DIEZEL)
        && (skin_match_name("KRANK REV1") == AMP_SKIN_MODERNBLACKPLEXI)
        && (skin_match_name("krankrev1") == AMP_SKIN_TONEXAMPBLACK),
        "ambiguous ToneNET keys require the original spelling");
    static const struct
    {
        const char* name;
        uint8_t skin;
        uint8_t older;
    } additions[] = {
        {"Silver Jubilee 2555 Test", AMP_SKIN_SILVERJUBILEE, AMP_SKIN_JCM},
        {"Dumble ODS Test", AMP_SKIN_DUMBLE, AMP_SKIN_JBDUMBLE1},
        {"Mezzabarba Test", AMP_SKIN_MEZZABARBA, AMP_SKIN_WHITEMODERN},
        {"Red Marshall Test", AMP_SKIN_MARSHALLRED, AMP_SKIN_JCM},
        {"Bassman 53 Test", AMP_SKIN_BASSMAN53, AMP_SKIN_FENDERTWEEDBIG},
        {"ENGL Powerball Test", AMP_SKIN_ENGLPOWERBALL, AMP_SKIN_ENGL},
        {"Tweed Champ Test", AMP_SKIN_FENDERTWEEDSMALL, AMP_SKIN_FENDERTWEEDBIG},
        {"JB Dumble 2 Test", AMP_SKIN_JBDUMBLE1, AMP_SKIN_JBDUMBLE1},
        {"JB Dumble 3 Test", AMP_SKIN_JBDUMBLE1, AMP_SKIN_JBDUMBLE1},
        {"JB Twin Test", AMP_SKIN_JBFENDERTWIN, AMP_SKIN_FENDERTWIN},
        {"AC30 Copper Test", AMP_SKIN_AC30, AMP_SKIN_AC30},
        {"JB Marshall MK4 Test", AMP_SKIN_JCM, AMP_SKIN_JCM},
        {"Suhr Riot Test", PEDAL_SKIN_MXRSINGLERED, PEDAL_SKIN_MXRSINGLEORANGE},
        {"Silver Klon Test", PEDAL_SKIN_KLONSILVER, PEDAL_SKIN_KLONGOLD},
        {"Bass Big Muff Test", PEDAL_SKIN_BIGMUFFBASS, PEDAL_SKIN_BIGMUFF},
        {"Portaflex Test", AMP_SKIN_AMPEGB15, AMP_SKIN_AMPEGCHROME},
        {"SVT-VR Test", AMP_SKIN_AMPEGVR, AMP_SKIN_AMPEGCHROME},
        {"SVT-CL Test", AMP_SKIN_AMPEGCL, AMP_SKIN_AMPEGCHROME},
        {"SVT-3 Pro Test", AMP_SKIN_AMPEGPRO, AMP_SKIN_AMPEGCHROME},
        {"RedSeven Test", AMP_SKIN_REDSEVEN, AMP_SKIN_WHITEMODERN},
        {"Dr. Z Test", AMP_SKIN_DRZ, AMP_SKIN_ELEGANTBLUE},
        {"Egnater Test", AMP_SKIN_EGNATER, AMP_SKIN_TONEXAMPBLACK},
        {"AD200 Test", AMP_SKIN_ORANGEBASS, AMP_SKIN_ORANGEOR120},
        {"Markbass Test", AMP_SKIN_MARKBASS, AMP_SKIN_BA500},
        {"Rumble 100 Test", AMP_SKIN_FENDERBASS, AMP_SKIN_BA500},
        {"Hartke Test", AMP_SKIN_HARTKE, AMP_SKIN_BA500},
        {"SWR SM-900 Test", AMP_SKIN_SWR, AMP_SKIN_BA500},
        {"Ashdown ABM Test", AMP_SKIN_ASHDOWN, AMP_SKIN_BA500},
        {"Mesa Subway Test", AMP_SKIN_MESASUBWAY, AMP_SKIN_BA500},
        {"Sunn Model T Test", AMP_SKIN_SUNN, AMP_SKIN_BA500},
        {"MXR Double Black Test", PEDAL_SKIN_MXRDOUBLEBLACK, PEDAL_SKIN_MXRDOUBLEBLACK},
        {"MXR Gold Test", PEDAL_SKIN_MXRSINGLEGOLD, PEDAL_SKIN_MXRSINGLEGOLD},
        {"Bluesy Driver Test", PEDAL_SKIN_IBANEZDARKBLUE, PEDAL_SKIN_IBANEZDARKBLUE},
    };
    for (size_t i = 0; i < sizeof(additions) / sizeof(additions[0]); i++)
    {
        check(skin_match_name(additions[i].name) == additions[i].skin
            && skin_get_older(additions[i].skin) == additions[i].older, additions[i].name);
    }
    check(skin_match_name("Fender Princeton Silver + Klon") == AMP_SKIN_SILVERFACE,
        "a pedal after the amp does not replace it");
    check(skin_match_name("FNDR TWDLX IN Clean Test") == AMP_SKIN_FENDERTWEEDBIG,
        "a title outside the catalog still uses the Tweed keyword rule");
    check((skin_match_name("Milkman Clean") == AMP_SKIN_MILKMAN)
        && (skin_match_name("Trace Elliot Bass") == AMP_SKIN_TRACE)
        && (skin_match_name("Acoustic 360 Bass") == AMP_SKIN_ACOUSTIC), "new amp pictures");
    check((skin_match_name("White Plexi") == AMP_SKIN_MODERNBLACKPLEXI)
        && (skin_match_name("Black Plexi") == AMP_SKIN_MODERNBLACKPLEXI)
        && (skin_match_name("Mesa Mark Wood") == AMP_SKIN_MESAMARKWOOD)
        && (skin_match_name("Jet City JCA") == AMP_SKIN_JETCITY)
        && (skin_match_name("Hughes Triamp") == AMP_SKIN_HUGHES)
        && (skin_match_name("Silverface") == AMP_SKIN_SILVERFACE)
        && (skin_match_name("Hot Rod Deluxe") == AMP_SKIN_FENDERHOTROD), "restored amp pictures");
    check((skin_get_older(AMP_SKIN_MILKMAN) == AMP_SKIN_WOODAMP)
        && (skin_get_older(AMP_SKIN_ACOUSTIC) == AMP_SKIN_BA500)
        && (skin_get_older(AMP_SKIN_TRACE) == AMP_SKIN_BA500), "fallbacks for older skins partitions");
    skin_choice_set("Perfect Marshall", AMP_SKIN_AC30COPPER);
    check(skin_choice_get("Perfect Marshall") == AMP_SKIN_AC30, "a saved choice of a merged picture shows the other one");
    skin_choice_set("Perfect Marshall", AMP_SKIN_AC30);
    check(skin_choice_get("Perfect Marshall") == AMP_SKIN_AC30, "manual choice overrides ToneNET");
    skin_choice_set("Perfect Marshall", SKIN_AUTOMATIC);
    check(skin_choice_get("Perfect Marshall") == AMP_SKIN_FRIEDMANN, "automatic restores ToneNET");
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
    return ((skin >= PEDAL_SKIN_BIGMUFF) && (skin < AMP_SKIN_BOGNER)) || (skin == PEDAL_SKIN_TONEXPEDAL)
        || ((skin >= PEDAL_SKIN_MXRSINGLERED) && (skin <= PEDAL_SKIN_BIGMUFFBASS));
}

static void test_unknown_pedals(void)
{
    check((skin_match_name("My Overdrive") == PEDAL_SKIN_TONEXPEDAL) && (skin_match_name("Jrok Dud OD Even") == PEDAL_SKIN_TONEXPEDAL)
        && (skin_match_name("Compressor") == PEDAL_SKIN_TONEXPEDAL), "an unknown pedal gets a plain pedal");
    check((skin_match_name("ABCD Drive BAL CAB") == AMP_SKIN_TONEXAMPBLACK) && (skin_match_name("Marshall Drive") == AMP_SKIN_JCM)
        && (skin_match_name("Fuzz") == PEDAL_SKIN_FUZZRED), "but not a channel of an amp or a known pedal");
}

static uint32_t get_place(uint8_t skin)
{
    uint32_t place = 0;

    while ((place < SkinOrderCount) && (SkinOrder[place] != skin))
    {
        place++;
    }
    return place;
}

// new pictures belong next to those of the same maker, not to the end
static void test_makers(void)
{
    static const uint8_t Makers[][8] =
    {
        {AMP_SKIN_FENDERTWIN, AMP_SKIN_SILVERFACE, AMP_SKIN_JBFENDERTWIN, AMP_SKIN_FENDERHOTROD, AMP_SKIN_FENDERTWEEDBIG, AMP_SKIN_FENDERTWEEDSMALL, AMP_SKIN_BASSMAN53},
        {AMP_SKIN_JBDUMBLE1, AMP_SKIN_DUMBLE},
        {AMP_SKIN_JCM, AMP_SKIN_JTM, AMP_SKIN_MODERNBLACKPLEXI, AMP_SKIN_SILVERJUBILEE, AMP_SKIN_MARSHALLRED},
        {AMP_SKIN_MESABOOGIEDUAL, AMP_SKIN_MESAMARKV, AMP_SKIN_MESAMARKWOOD, AMP_SKIN_LONESTAR},
        {AMP_SKIN_5150, AMP_SKIN_EVH},
        {AMP_SKIN_ENGL, AMP_SKIN_ENGLPOWERBALL},
        {PEDAL_SKIN_KLONGOLD, PEDAL_SKIN_KLONSILVER},
        {PEDAL_SKIN_BIGMUFF, PEDAL_SKIN_BIGMUFFBASS},
    };
    bool is_together = true;

    for (uint32_t maker = 0; maker < sizeof(Makers) / sizeof(Makers[0]); maker++)
    {
        // 0 is AMP_SKIN_JCM, which is only the first one of a maker
        for (uint32_t index = 1; (index < 8) && (Makers[maker][index] != 0); index++)
        {
            is_together &= get_place(Makers[maker][index]) == get_place(Makers[maker][index - 1]) + 1;
        }
    }
    check(is_together, "the pictures of a maker are side by side");
    check((get_place(AMP_SKIN_FENDERTWIN) < get_place(AMP_SKIN_JCM)) && (get_place(AMP_SKIN_JCM) < get_place(AMP_SKIN_5150))
        && (get_place(AMP_SKIN_5150) < get_place(AMP_SKIN_AMPEGCHROME)), "from clean to high gain, then bass");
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

    bool is_in_order = (skin_section_start(0) == 0) && (skin_section_start(SKIN_SECTIONS) == SkinOrderCount);
    bool has_pedals_last = true;
    uint32_t rows = 0;
    for (uint32_t section = 0; section < SKIN_SECTIONS; section++)
    {
        uint32_t start = skin_section_start(section);
        uint32_t end = skin_section_start(section + 1);

        is_in_order &= (start < end) && (skin_section_first_row(section) == rows)
            && (skin_section_of(start) == section) && (skin_section_of(end - 1) == section);
        has_pedals_last &= (is_pedal(SkinOrder[start]) == (section == SKIN_SECTIONS - 1)) && (is_pedal(SkinOrder[end - 1]) == (section == SKIN_SECTIONS - 1));
        rows += (end - start + SKIN_COLUMNS - 1) / SKIN_COLUMNS;
    }
    check(is_in_order && (skin_section_first_row(SKIN_SECTIONS) == rows), "every picture is in one section");
    check(has_pedals_last, "the last section has all pedals and nothing else");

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
    check(skin_choice_get("My old choice") == AMP_SKIN_JTM, "a choice from before the merge is kept");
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
    test_tonenet_catalog();
    test_typing_errors();
    test_unknown_pedals();
    test_merged_skins();
    test_makers();
    test_skin_choice();
    test_stage_buttons();
    return failures;
}
