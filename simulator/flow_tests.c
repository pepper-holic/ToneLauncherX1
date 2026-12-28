// What a player does one after the other: knobs, quick changes of the preset, scenes, power off. Part of module_tests.exe
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "esp_err.h"
#include "control.h"
#include "solo_boost.h"
#include "tone_backup.h"
#include "tone_memory.h"
#include "tone_scenes.h"
#include "tone_snapshot.h"
#include "tone_sync.h"

#define PRESET  7
#define OTHER   8
#define KNOB    3
#define QUIET   3000

static int failures;
static tModellerParameter* params;
static uint32_t now;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static void set_tone(float value)
{
    for (int index = 0; index < TONEX_PARAM_LAST; index++)
    {
        params[index].Value = value;
    }
}

static void wait(uint16_t preset, uint32_t time_ms)
{
    now += time_ms;
    tone_sync_run(preset, now);
}

static void load(uint16_t preset, const char* name)
{
    tone_snapshot_preset_loaded(preset);
    tone_sync_preset_loaded(preset, name);
}

static void leave(uint16_t new_preset)
{
    tone_sync_preset_leaving(new_preset);
    tone_snapshot_preset_changing(new_preset);
    wait(new_preset, 5);
}

static void switch_on(uint16_t preset, const char* name)
{
    tone_snapshot_reset();
    tone_memory_load();
    load(preset, name);
}

// the preset is known and saved
static void start(float value)
{
    set_tone(value);
    switch_on(PRESET, "A");
    tone_memory_keep_pedal(PRESET);
    tone_memory_save(PRESET);
}

static bool is_asking(void)
{
    uint16_t preset;
    return tone_memory_get_question(&preset) != TONE_MEMORY_SAME;
}

static bool send_next(void)
{
    uint16_t index;
    float value;
    bool is_found = tone_snapshot_get_next_change(&index, &value);

    if (is_found)
    {
        params[index].Value = value;
    }
    return is_found;
}

static void test_knob_and_change(void)
{
    start(1);
    wait(PRESET, 300);
    params[KNOB].Value = 5;
    leave(OTHER);
    set_tone(2);
    load(OTHER, "B");
    leave(PRESET);
    set_tone(1);
    params[KNOB].Value = 5;
    load(PRESET, "A");
    check(!is_asking(), "turn a knob, change the preset at once and come back");
    switch_on(PRESET, "A");
    check(!is_asking(), "and after a loss of power");

    params[KNOB].Value = 6;
    leave(PRESET);
    load(PRESET, "A");
    params[KNOB].Value = 7;
    wait(PRESET, 300);
    wait(PRESET, QUIET);
    switch_on(PRESET, "A");
    check(!is_asking(), "select the same preset and turn a knob");
}

static void test_scene_and_change(void)
{
    start(1);
    set_tone(4);
    tone_scenes_capture(PRESET, 0);
    set_tone(1);
    tone_snapshot_start_scene(PRESET, 0, PRESET);
    send_next();
    send_next();
    float sent = params[0].Value;
    leave(OTHER);
    set_tone(2);
    load(OTHER, "B");
    leave(PRESET);
    set_tone(1);
    params[0].Value = sent;
    params[1].Value = sent;
    load(PRESET, "A");
    check(!is_asking(), "change the preset while a scene is being sent");
    tone_scenes_clear(PRESET);
}

static void test_half_sent_tone(void)
{
    float values[TONEX_PARAM_LAST];

    start(1);
    set_tone(3);
    switch_on(PRESET, "A");
    tone_sync_answer(PRESET, TONE_ANSWER_CONTROLLER, PRESET);
    send_next();
    leave(OTHER);
    leave(PRESET);
    load(PRESET, "A");
    wait(PRESET, 300);
    check(is_asking() && tone_memory_get(PRESET, values) && (values[TONEX_PARAM_LAST - 1] == 1), "go away and come back while the tone of the controller is being sent");
    tone_sync_answer(PRESET, TONE_ANSWER_CONTROLLER, PRESET);
    while (send_next())
    {
    }
    check(params[TONEX_PARAM_LAST - 1].Value == 1, "it can be sent again");
}

static void test_scene_on_stage(void)
{
    float values[TONEX_PARAM_LAST];
    char text[80];

    start(1);
    params[KNOB].Value = 2;
    tone_scenes_capture(PRESET, 0);
    params[KNOB].Value = 1;
    params[KNOB + 1].Value = 8;
    tone_scenes_capture(PRESET, 1);
    params[KNOB + 1].Value = 1;

    // changed with the pedal, and a scene is used before the question is answered
    params[KNOB + 2].Value = 6;
    strcpy(params[KNOB + 1].Name, "WRONG");
    strcpy(params[KNOB + 2].Name, "RIGHT");
    switch_on(PRESET, "A");
    tone_snapshot_start_scene(PRESET, 1, PRESET);
    while (send_next())
    {
    }
    tone_memory_describe(PRESET, text, sizeof(text));
    check(strcmp(text, "RIGHT") == 0, "the question names what was changed, not the scene");
    tone_sync_answer(PRESET, TONE_ANSWER_PEDAL_AND_SCENES, PRESET);
    check(tone_scenes_get(PRESET, 0, values) && (values[KNOB + 1] == 1), "a scene used on stage doesn't spread into the others");
    check((values[KNOB + 2] == 6) && (values[KNOB] == 2), "the change of the pedal does");
    tone_scenes_clear(PRESET);
}

static void test_restart_after_knob(void)
{
    uint16_t preset;

    start(1);
    wait(PRESET, 300);
    params[KNOB].Value = 9;
    check(tone_sync_take_unsaved(&preset) && (preset == PRESET), "turn a knob and restart or unplug the pedal at once");
    tone_memory_save(preset);
    check(!tone_sync_take_unsaved(&preset), "it is saved once");
    switch_on(PRESET, "A");
    check(!is_asking(), "no question afterwards");
}

static void test_later_and_backup(void)
{
    start(1);
    params[KNOB].Value = 9;
    switch_on(PRESET, "A");
    tone_sync_answer(PRESET, TONE_ANSWER_LATER, PRESET);
    tone_sync_backup_restored();
    params[KNOB].Value = 5;
    wait(PRESET, 300);
    wait(PRESET, QUIET);
    switch_on(PRESET, "A");
    check(!is_asking(), "Later, restore the backup, switch off and on");
}

static void test_boost_and_volume(void)
{
    float* volume = &params[TONEX_GLOBAL_MASTER_VOLUME].Value;

    params[TONEX_GLOBAL_MASTER_VOLUME].Max = 3;
    params[TONEX_GLOBAL_MASTER_VOLUME].Min = -40;
    *volume = -10;
    solo_boost_set(true);
    solo_boost_track(now);
    *volume = -5;
    solo_boost_track(now += 100);
    solo_boost_track(now += QUIET);
    solo_boost_load();
    solo_boost_volume_received(-5);
    check(solo_boost_is_on(), "Boost, turn the volume, loss of power: Boost is still on");
    solo_boost_set(false);
    check(*volume == -8, "and goes down by what it went up");

    solo_boost_set(true);
    *volume = -39;
    solo_boost_track(now += 100);
    solo_boost_set(false);
    check(*volume == -40, "but never below the lowest volume of the pedal");
    *volume = -8;
}

int test_flows(void)
{
    failures = 0;
    tonex_params_get_locked_access(&params);
    tonex_params_release_locked_access();
    test_knob_and_change();
    test_scene_and_change();
    test_half_sent_tone();
    test_scene_on_stage();
    test_restart_after_knob();
    test_later_and_backup();
    test_boost_and_volume();
    return failures;
}
