// Songs of a setlist, the comparison of two tones and pasted effects, with the pedal of usb_tests.c
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "esp_err.h"
#include "control.h"
#include "effect_clipboard.h"
#include "setlist.h"
#include "solo_boost.h"
#include "tone_scenes.h"
#include "tone_snapshot.h"
#include "tonex_params.h"
#include "usb_comms.h"
#include "usb_stubs.h"
#include "song_tests.h"

#define ENOUGH      400             // passes to send a whole tone
#define KNOB        TONEX_PARAM_EQ_BASS

static const tSongTools* pedal;

static float get_knob(uint16_t index)
{
    tModellerParameter* params;

    tonex_params_get_locked_access(&params);
    float value = params[index].Value;
    tonex_params_release_locked_access();
    return value;
}

static void turn_knob(uint16_t index, float value)
{
    tModellerParameter* params;

    tonex_params_get_locked_access(&params);
    params[index].Value = value;
    tonex_params_release_locked_access();
}

static void add(uint8_t command, uint32_t payload)
{
    usb_commands_add(&(tUSBMessage){.Command = command, .Payload = payload});
}

static uint32_t make_song(uint8_t preset, uint8_t scene, uint8_t bpm)
{
    return ((uint32_t)preset << 16) | ((uint32_t)scene << 8) | bpm;
}

static void load(uint8_t preset)
{
    pedal->send_state(preset);
    pedal->send_preset(preset, preset);
    pedal->run(ENOUGH);
}

static void test_song(void)
{
    static float scenes[TONE_SCENE_COUNT][TONEX_PARAM_LAST];

    for (uint16_t index = 0; index < TONEX_PARAM_LAST; index++)
    {
        scenes[1][index] = 1.0f;
    }
    tone_scenes_load();
    tone_scenes_set(4, 1 << 1, scenes[0]);
    load(3);

    usb_state.param = 0;
    add(USB_COMMAND_SET_PRESET, 4);
    add(USB_COMMAND_PLAY_SONG, make_song(4, 2, 96));
    pedal->run(20);
    pedal->check(usb_state.param != TONEX_GLOBAL_BPM, "a song waits for its preset");
    load(4);
    pedal->check((usb_state.param == TONEX_GLOBAL_BPM) && (usb_state.value == 96.0f), "then the tempo is set");
    pedal->check((get_knob(KNOB) == 1.0f) && !tone_snapshot_is_restoring(), "and the scene is loaded");

    usb_state.param = 0;
    add(USB_COMMAND_PLAY_SONG, make_song(4, 0, 80));
    pedal->run(ENOUGH);
    pedal->check((usb_state.param == TONEX_GLOBAL_BPM) && (usb_state.value == 80.0f), "the next song can have the same preset");

    usb_state.param = 0;
    usb_state.shown_preset = 4;
    add(USB_COMMAND_PLAY_SONG, ((uint32_t)SONG_BOOST_ON << 24) | make_song(4, 0, 0));
    pedal->run(ENOUGH);
    pedal->check(solo_boost_is_on() && (usb_state.param == TONEX_GLOBAL_MASTER_VOLUME), "a song switches Boost on");
    add(USB_COMMAND_PLAY_SONG, make_song(4, 0, 90));
    pedal->run(ENOUGH);
    pedal->check(solo_boost_is_on(), "it stays when the next one leaves it");
    add(USB_COMMAND_PLAY_SONG, ((uint32_t)SONG_BOOST_OFF << 24) | make_song(4, 0, 0));
    pedal->run(ENOUGH);
    pedal->check(!solo_boost_is_on(), "and the next one switches it off");
    usb_state.shown_preset = 0;

    usb_state.param = 0;
    add(USB_COMMAND_SET_PRESET, 5);
    add(USB_COMMAND_PLAY_SONG, make_song(5, 0, 70));
    add(USB_COMMAND_SET_PRESET, 6);
    pedal->run(20);
    load(6);
    pedal->check(usb_state.param != TONEX_GLOBAL_BPM, "a song that was skipped changes nothing");

    usb_state.param = 0;
    add(USB_COMMAND_SET_PRESET, 5);
    add(USB_COMMAND_PLAY_SONG, make_song(5, 0, 70));
    add(USB_COMMAND_SET_PRESET, 6);
    add(USB_COMMAND_SET_PRESET, 5);
    pedal->run(20);
    load(5);
    pedal->check(usb_state.param != TONEX_GLOBAL_BPM, "also if the same preset comes back");
}

// The tone of a preset takes a moment to arrive, and the song must not be loud until then
static void test_quiet_song(void)
{
    usb_state.shown_preset = 5;
    load(5);
    solo_boost_set(true);
    solo_boost_set(false);
    solo_boost_set(true);
    usb_state.shown_preset = 4;
    load(4);
    pedal->check(!solo_boost_is_on(), "a preset without Boost after one with it");

    usb_state.volume_changes = 0;
    usb_state.shown_preset = 5;
    add(USB_COMMAND_SET_PRESET, 5);
    add(USB_COMMAND_PLAY_SONG, ((uint32_t)SONG_BOOST_OFF << 24) | make_song(5, 0, 0));
    pedal->run(5);
    pedal->send_state(5);
    pedal->run(20);
    pedal->check(!solo_boost_is_on() && (usb_state.volume_changes == 0), "a song without Boost is not loud at first");
    load(5);
    pedal->check(!solo_boost_is_on() && (usb_state.volume_changes == 0), "and not later");

    solo_boost_set(false);
    usb_state.shown_preset = 0;
}

static void compare(void)
{
    add(USB_COMMAND_COMPARE_TONES, 0);
    pedal->run(ENOUGH);
}

static void test_compare(void)
{
    load(3);
    float first = get_knob(KNOB);
    compare();
    pedal->check(tone_snapshot_get_compare_side() == COMPARE_NONE, "without a change there is nothing to compare");
    turn_knob(KNOB, first + 2);
    compare();
    pedal->check((get_knob(KNOB) == first) && (tone_snapshot_get_compare_side() == COMPARE_A), "first back to the tone before the changes");
    compare();
    pedal->check((get_knob(KNOB) == first + 2) && (tone_snapshot_get_compare_side() == COMPARE_B), "then the changed one");
    turn_knob(KNOB, first + 3);
    compare();
    compare();
    pedal->check(get_knob(KNOB) == first + 3, "a change while comparing is kept");
    compare();
    add(USB_COMMAND_RESTORE_TONE, 0);
    pedal->run(ENOUGH);
    pedal->check(tone_snapshot_get_compare_side() == COMPARE_NONE, "undo ends the comparison");
    turn_knob(KNOB, first + 2);
    compare();
    static float scenes[TONE_SCENE_COUNT][TONEX_PARAM_LAST];
    tone_scenes_set(3, 1, scenes[0]);
    add(USB_COMMAND_LOAD_SCENE, 3 << 8);
    pedal->run(ENOUGH);
    compare();
    pedal->check((get_knob(KNOB) == first) && (tone_snapshot_get_compare_side() == COMPARE_A), "a scene is compared with the tone before the changes");
    load(4);
    pedal->check(tone_snapshot_get_compare_side() == COMPARE_NONE, "another preset starts again");

    float before = get_knob(KNOB);
    turn_knob(KNOB, before + 2);
    usb_state.send_fails = true;
    compare();
    usb_state.send_fails = false;
    pedal->run(ENOUGH);
    pedal->check(get_knob(KNOB) == before + 2, "the pedal did not take the tone");
    compare();
    pedal->check((get_knob(KNOB) == before) && (tone_snapshot_get_compare_side() == COMPARE_A), "the next touch sends the same side again");
    compare();
    pedal->check(get_knob(KNOB) == before + 2, "and both tones are kept");
}

static void test_paste(void)
{
    uint16_t source = 0;

    load(3);
    pedal->check(!effect_clipboard_has(TONE_EFFECT_EQ, &source) && !effect_clipboard_copy(TONE_EFFECT_ALL, 3), "nothing is copied at first");
    effect_clipboard_copy(TONE_EFFECT_EQ, 3);
    float copied = get_knob(KNOB);
    load(6);
    float gain = get_knob(TONEX_PARAM_MODEL_GAIN);
    pedal->check(effect_clipboard_has(TONE_EFFECT_EQ, &source) && (source == 3) && (get_knob(KNOB) != copied), "an effect of another preset");
    add(USB_COMMAND_PASTE_EFFECT, TONE_EFFECT_EQ);
    pedal->run(ENOUGH);
    pedal->check((get_knob(KNOB) == copied) && (get_knob(TONEX_PARAM_MODEL_GAIN) == gain), "pasting changes only this effect");

    static float scenes[TONE_SCENE_COUNT][TONEX_PARAM_LAST];
    tone_scenes_set(6, 1, scenes[0]);
    add(USB_COMMAND_LOAD_SCENE, 6 << 8);
    pedal->run(3);
    pedal->check(tone_snapshot_is_restoring(), "a scene is on its way");
    add(USB_COMMAND_PASTE_EFFECT, TONE_EFFECT_EQ);
    pedal->run(ENOUGH);
    pedal->check((get_knob(KNOB) == 0.0f) && (get_knob(TONEX_PARAM_MODEL_GAIN) == 0.0f), "it is not cut off by pasting");
    add(USB_COMMAND_PASTE_EFFECT, TONE_EFFECT_REVERB);
    add(USB_COMMAND_PASTE_EFFECT, 99);
    pedal->run(ENOUGH);
    pedal->check(strcmp(usb_state.toast, "Nothing to paste") == 0, "effects that were not copied can't be pasted");
}

void test_songs(const tSongTools* tools)
{
    pedal = tools;
    test_song();
    test_quiet_song();
    test_compare();
    test_paste();
}
