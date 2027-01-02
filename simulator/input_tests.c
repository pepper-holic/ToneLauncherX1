// Footswitches and MIDI, from the switch to the request for the pedal
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// the static functions too
#include "../source/main/footswitches.c"
#include "midi_actions.h"
#include "solo_boost.h"
#include "tone_scenes.h"
#include "control_stubs.h"
#include "scene_switch_tests.h"

#define PRESETS         20
#define CHANNEL         0
#define MIDI_BPM_LOW    99          // these two can't be chosen for a footswitch
#define MIDI_BPM_HIGH   100
#define RANDOM_ROUNDS   200000

static uint16_t press_switches(tFootswitchHandler* handler, uint8_t mode, uint16_t switches)
{
    fake_system.preset = FAKE_NO_PRESET;
    // one shoe rarely meets two switches at the same time
    for (uint16_t part = switches & (~switches + 1); part != 0; part = (part == switches) ? 0 : switches)
    {
        fake_system.switches = part;
        footswitch_handle_banked(handler, (tFootswitchLayoutEntry*)&FootswitchLayouts[mode]);
    }
    fake_system.switches = 0;
    footswitch_handle_banked(handler, (tFootswitchLayoutEntry*)&FootswitchLayouts[mode]);
    footswitch_handle_banked(handler, (tFootswitchLayoutEntry*)&FootswitchLayouts[mode]);
    control_drain();
    return fake_system.preset;
}

static void test_layouts(void)
{
    char text[100];

    for (uint8_t mode = FOOTSWITCH_LAYOUT_1X3; mode < FOOTSWITCH_LAYOUT_1X4_BINARY; mode++)
    {
        const tFootswitchLayoutEntry* layout = &FootswitchLayouts[mode];
        tFootswitchHandler* handler = &FootswitchControl.Handlers[FOOTSWITCH_HANDLER_EXTERNAL_PRESETS];
        bool is_right = true;
        uint8_t reached = 0;

        control_set_config_item_int(CONFIG_ITEM_LOOP_AROUND, 0);
        control_drain();
        footswitches_init(NULL, NULL);
        FootswitchControl.external_switch_mode = mode;
        handler->footswitch_multiple_reader = &footswitch_read_multiple_offboard;
        for (uint8_t bank = 0; bank * layout->presets_per_bank < PRESETS; bank++)
        {
            for (uint8_t button = 0; button < layout->presets_per_bank; button++)
            {
                uint8_t wanted = bank * layout->presets_per_bank + button;
                uint16_t preset = press_switches(handler, mode, (uint16_t)(1 << button));

                is_right &= preset == ((wanted < PRESETS) ? wanted : FAKE_NO_PRESET);
                reached += preset < PRESETS;
            }
            is_right &= press_switches(handler, mode, layout->bank_up_switch_mask) == FAKE_NO_PRESET;
        }
        for (uint8_t bank = 0; bank < PRESETS; bank++)
        {
            is_right &= press_switches(handler, mode, layout->bank_down_switch_mask) == FAKE_NO_PRESET;
        }
        is_right &= press_switches(handler, mode, 1) == 0;
        snprintf(text, sizeof(text), "footswitch layout %u: all presets, bank up and down", (unsigned)mode);
        check(is_right && (reached == PRESETS), text);
    }
}

static void test_previous_and_next(void)
{
    tFootswitchHandler handler = {.footswitch_single_reader = &footswitch_read_single_onboard};

    control_set_usb_status(1);
    control_sync_preset_details(7, "NAME");
    control_drain();
    fake_system.onboard = 1 << FOOTSWITCH_2;
    uint32_t requests = fake_system.preset_requests;
    for (int pass = 0; pass < 100; pass++)
    {
        footswitch_handle_dual_mode(&handler);
    }
    control_drain();
    check((fake_system.preset == 8) && (fake_system.preset_requests == requests + 1), "holding next is one step");
    fake_system.onboard = 0;
    for (int pass = 0; pass < 20; pass++)
    {
        footswitch_handle_dual_mode(&handler);
    }
    fake_system.onboard = 1 << FOOTSWITCH_1;
    footswitch_handle_dual_mode(&handler);
    control_drain();
    check(fake_system.preset == 6, "previous works after it was let go");
    fake_system.onboard = 0;
}

// each function that the settings page offers for a footswitch
static void test_offered_functions(void)
{
    tone_scenes_capture((uint16_t)control_get_current_preset_index(), 1);
    tone_scenes_capture((uint16_t)control_get_current_preset_index(), 2);
    FILE* file = fopen(WEB_FOLDER "/midi_functions.js", "r");
    char line[300];
    int count = 0;
    bool is_working = true;

    while ((file != NULL) && (fgets(line, sizeof(line), file) != NULL))
    {
        int number;

        // 0 is what a footswitch has before a function is chosen
        if ((sscanf(line, " [%d,", &number) != 1) || (number == 0))
        {
            continue;
        }
        tExternalFootswitchEffectConfig config = {.Switch = 0, .CC = (uint8_t)number, .Value_1 = 1, .Value_2 = 2};
        fake_system.scene = -1;
        uint32_t before = fake_system.param_changes + fake_system.preset_requests;
        for (int press = 0; press < 2; press++)
        {
            fake_system.time_ms += 500;
            footswitch_toggle_effect(&config, 0, MIDI_FEEDBACK_SOURCE_LOCAL);
            control_drain();
        }
        if ((fake_system.param_changes + fake_system.preset_requests == before) && (fake_system.scene < 0))
        {
            printf("CC %d does nothing: %s", number, line);
            is_working = false;
        }
        count++;
    }
    if (file != NULL)
    {
        fclose(file);
    }
    check(is_working && (count > 80), "each function of the settings page does something");
}

static void test_same_parameter(void)
{
    bool is_same = true;

    for (int number = 0; number < 128; number++)
    {
        uint32_t before = fake_system.param_changes;
        midi_helper_adjust_param_via_midi((uint8_t)number, 1, MIDI_FEEDBACK_SOURCE_LOCAL);
        control_drain();
        uint16_t param = midi_helper_get_param_for_change_num((uint8_t)number, 1, 1);
        if ((fake_system.param_changes != before) && (number != MIDI_BPM_LOW) && (number != MIDI_BPM_HIGH) && (param != fake_system.param))
        {
            printf("CC %d changes %u, not %u\n", number, (unsigned)fake_system.param, (unsigned)param);
            is_same = false;
        }
    }
    check(is_same, "a footswitch looks at the parameter that it changes");
}

static void send(uint8_t status, uint8_t first, uint8_t second, midi_feedback_source_t source)
{
    uint8_t packet[] = {0x80, 0x80, status, first, second};
    uint16_t length = ((status & 0xF0) == 0xC0) ? 4 : 5;

    midi_helper_process_incoming_data(packet, length, CHANNEL, 1, source);
    control_drain();
}

static void test_chocolate(void)
{
    fake_system.is_performance = false;
    send(0xC0, 5, 0, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    check(fake_system.preset == 5, "program change 5 selects a preset");
    send(0xC3, 9, 0, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    check(fake_system.preset == 5, "another channel is ignored");

    control_sync_preset_details(5, "NAME");
    control_drain();
    tone_scenes_capture(5, 0);
    fake_system.is_performance = true;
    fake_system.preset = FAKE_NO_PRESET;
    send(0xC0, 4, 0, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    check((fake_system.scene == 0) && (fake_system.preset == FAKE_NO_PRESET), "in the performance mode the first button is scene 1");
    fake_system.scene = -1;
    send(0xC0, 5, 0, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    check((fake_system.scene == -1) && (strcmp(fake_system.toast, "Nothing saved here yet") == 0), "an empty scene only tells that it is empty");
    send(0xC0, 7, 0, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    bool is_on = solo_boost_is_on();
    send(0xC0, 7, 0, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    check(is_on && !solo_boost_is_on(), "the fourth button switches the boost on and off");
    send(0xB0, 3, 5, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    check(fake_system.preset == 6, "bank up is the next preset");
    send(0xB0, 2, 5, MIDI_FEEDBACK_SOURCE_BLE_CENTRAL);
    check(fake_system.preset == 4, "bank down is the previous preset");
    fake_system.is_performance = false;
}

static void test_random_midi(void)
{
    uint8_t data[24];

    srand(11);
    fake_system.bad_values = 0;
    for (int round = 0; round < RANDOM_ROUNDS; round++)
    {
        uint16_t length = (uint16_t)(1 + rand() % sizeof(data));

        for (uint16_t index = 0; index < length; index++)
        {
            data[index] = (uint8_t)((rand() % 3 == 0) ? 0x80 | (rand() % 0x50) : rand() % 128);
        }
        fake_system.is_performance = rand() % 2;
        midi_helper_process_incoming_data(data, length, CHANNEL, (uint8_t)(rand() % 2), (midi_feedback_source_t)(rand() % 6));
        control_drain();
    }
    fake_system.is_performance = false;
    check(fake_system.bad_values == 0, "random MIDI only sends values in the range of the pedal");
    check((fake_system.lock_errors == 0) && (fake_system.locks == 0), "each lock was given back");
}

static void test_binary_mode(void)
{
    tFootswitchHandler handler = {.footswitch_single_reader = &footswitch_read_single_onboard};
    const uint8_t pins[] = {FOOTSWITCH_1, FOOTSWITCH_2};

    fake_system.preset = FAKE_NO_PRESET;
    fake_system.onboard = (1 << pins[0]) | (1 << pins[1]);
    footswitch_handle_quad_binary(&handler);
    control_drain();
    check(fake_system.preset == 3, "two of four switches are preset 3 in binary");

    bool is_quiet = true;
    uint32_t requests = fake_system.preset_requests;
    for (int index = 0; index < 2; index++)
    {
        fake_system.failed_inputs = 1 << pins[index];
        footswitch_handle_quad_binary(&handler);
        control_drain();
        is_quiet &= fake_system.preset_requests == requests;
    }
    fake_system.failed_inputs = 0;
    footswitch_handle_quad_binary(&handler);
    control_drain();
    check(is_quiet && (fake_system.preset_requests == requests), "a switch that can't be read doesn't select another preset");
    fake_system.onboard = 0;
    footswitch_handle_quad_binary(&handler);
    control_drain();
    check(fake_system.preset == 0, "all released is the first preset");
}

static void hold_reset(uint32_t* timer, int passes)
{
    for (int pass = 0; pass < passes; pass++)
    {
        footswitch_check_reset(timer);
    }
    control_drain();
}

static void test_reset_by_foot(void)
{
    uint32_t timer = 0;

    fake_system.restarts = 0;
    control_set_config_item_int(CONFIG_ITEM_MIDI_CHANNEL, 9);
    control_drain();
    fake_system.onboard = 1 << FOOTSWITCH_1;
    fake_system.toast[0] = 0;
    hold_reset(&timer, BUTTON_FACTORY_RESET_WARNING - 1);
    check(fake_system.toast[0] == 0, "holding the first switch for a moment shows nothing");
    hold_reset(&timer, 1);
    check(fake_system.toast[0] != 0, "then it warns of the reset");
    fake_system.failed_inputs = 1 << FOOTSWITCH_1;
    hold_reset(&timer, 1000);
    fake_system.failed_inputs = 0;
    fake_system.onboard = 0;
    hold_reset(&timer, 1);
    fake_system.onboard = 1 << FOOTSWITCH_1;
    hold_reset(&timer, BUTTON_FACTORY_RESET_TIME - 1);
    check((fake_system.restarts == 0) && (control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL) == 9), "letting go in time keeps the settings");
    hold_reset(&timer, 100);
    check((fake_system.restarts == 1) && (control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL) != 9), "holding on resets them, once");
    fake_system.onboard = 0;
}

static void test_values_in_use(void)
{
    const uint8_t values[] = {0, 1, MIDI_BOOL_TOGGLE, 127};
    float usual[4][128];
    uint32_t bad_values = fake_system.bad_values;
    bool is_same = true;
    int refused = 0;

    // what is sent for each number, first as usual, then while the values are in use
    for (int pass = 0; pass < 2; pass++)
    {
        fake_system.is_locked = pass == 1;
        for (int index = 0; index < 4; index++)
        {
            for (int cc = 0; cc < 128; cc++)
            {
                uint32_t changes = fake_system.param_changes;
                esp_err_t err = midi_helper_tonex_adjust_param_via_midi((uint8_t)cc, values[index], MIDI_FEEDBACK_SOURCE_USB);
                float value = (fake_system.param_changes != changes) ? fake_system.value : NAN;

                if (pass == 0)
                {
                    usual[index][cc] = value;
                }
                else if (isnan(value))
                {
                    refused += !isnan(usual[index][cc]);
                    is_same &= isnan(usual[index][cc]) || (err != ESP_OK);
                }
                else
                {
                    is_same &= value == usual[index][cc];
                }
            }
            control_drain();
        }
    }
    fake_system.is_locked = false;
    check(is_same && (fake_system.bad_values == bad_values), "no wrong value is sent while the values are in use elsewhere");
    check(refused > 0, "what depends on them is refused instead");
}

static void press_direct(uint8_t number)
{
    fake_system.onboard = 1 << ((number == 0) ? FOOTSWITCH_1 : FOOTSWITCH_2);
    poll_onboard_switches();
    fake_system.onboard = 0;
    poll_onboard_switches();
    poll_onboard_switches();
}

// as footswitch_task() does it
static void poll_expander(void)
{
    if (FootswitchControl.external_switch_mode == FOOTSWITCH_LAYOUT_1X2)
    {
        footswitch_handle_dual_mode(&FootswitchControl.Handlers[FOOTSWITCH_HANDLER_EXTERNAL_PRESETS]);
    }
    footswitch_handle_effects(&FootswitchControl.Handlers[FOOTSWITCH_HANDLER_EXTERNAL_EFFECTS],
        FootswitchControl.ExternalFootswitchEffectHandler, MAX_EXTERNAL_EFFECT_FOOTSWITCHES);
}

static void press_expander(uint8_t number)
{
    fake_system.switches = (uint16_t)(1 << number);
    poll_expander();
    fake_system.switches = 0;
    for (int sample = 0; sample <= FOOTSWITCH_SAMPLE_COUNT; sample++)
    {
        poll_expander();
    }
}

static void test_wired_scenes(void)
{
    test_scene_switches("4.3B", CONFIG_ITEM_INT_FOOTSW_EFFECT1_SW, CONFIG_ITEM_FOOTSWITCH_MODE, 2, press_direct);
    for (uint8_t count = 4; count <= 16; count += 4)
    {
        test_scene_switches("SX1509", CONFIG_ITEM_EXT_FOOTSW_EFFECT1_SW, CONFIG_ITEM_EXT_FOOTSW_PRESET_LAYOUT, count, press_expander);
    }
}

void test_inputs(void)
{
    control_set_usb_status(1);
    control_drain();
    test_layouts();
    test_previous_and_next();
    test_offered_functions();
    test_same_parameter();
    test_chocolate();
    test_random_midi();
    test_binary_mode();
    test_reset_by_foot();
    test_values_in_use();
    test_wired_scenes();
}
