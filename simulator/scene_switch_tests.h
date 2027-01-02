// Scenes and Boost by footswitches that are wired to the controller. Included after footswitches.c, by the tests of each board
#include "solo_boost.h"
#include "tone_scenes.h"

#define SCENE_PRESET    7
#define SCENE_CC        97
#define BOOST_CC        96
#define NEXT_CC         87
#define PREVIOUS_CC     86

typedef void (*tPressSwitch)(uint8_t number);

static void assign_switch(int first_item, uint8_t effect, uint8_t number, uint8_t control, uint8_t value_1, uint8_t value_2)
{
    const uint8_t values[] = {number, control, value_1, value_2};

    for (int part = 0; part < 4; part++)
    {
        control_set_config_item_int(first_item + effect * 4 + part, values[part]);
    }
}

static int press_for_scene(tPressSwitch press, uint8_t number)
{
    fake_system.scene = -1;
    press(number);
    control_drain();
    if (fake_system.scene >= 0)
    {
        // as the pedal does it
        tone_scenes_use(SCENE_PRESET, (uint8_t)fake_system.scene);
    }
    return fake_system.scene;
}

// the preset that is there after it
static uint16_t press_for_preset(tPressSwitch press, uint8_t number)
{
    press(number);
    control_drain();
    // as the pedal answers it
    control_sync_preset_details(fake_system.preset, "NAME");
    control_drain();
    return fake_system.preset;
}

// "count" switches, from the saved settings to the request for the pedal
static void test_scene_switches(const char* board, int first_item, int layout_item, uint8_t count, tPressSwitch press)
{
    char text[120];
    float min_volume;
    float max_volume;

    tonex_params_get_min_max(TONEX_GLOBAL_MASTER_VOLUME, &min_volume, &max_volume);

    control_sync_preset_details(SCENE_PRESET, "NAME");
    control_set_config_item_int(layout_item, FOOTSWITCH_LAYOUT_DISABLED);
    for (uint8_t effect = 0; effect < 4; effect++)
    {
        assign_switch(first_item, effect, SWITCH_NOT_USED, 0, 0, 0);
    }
    assign_switch(first_item, 0, 0, SCENE_CC, 0, 1);
    assign_switch(first_item, 1, 1, BOOST_CC, 0, 1);
    if (count > 2)
    {
        assign_switch(first_item, 2, count - 1, SCENE_CC, 2, 2);
        assign_switch(first_item, 3, count - 2, NEXT_CC, 0, 1);
    }
    control_save_user_data(1);
    control_drain();
    restart_board();
    control_set_usb_status(1);
    control_sync_preset_details(SCENE_PRESET, "NAME");
    control_drain();
    footswitches_init(NULL, NULL);
    configure_switches();

    tone_scenes_clear(SCENE_PRESET);
    fake_system.toast[0] = 0;
    snprintf(text, sizeof(text), "%s, %u switches: an empty scene only tells that it is empty", board, (unsigned)count);
    check((press_for_scene(press, 0) == -1) && (strcmp(fake_system.toast, "Nothing saved here yet") == 0), text);

    for (uint8_t scene = 0; scene < TONE_SCENE_COUNT; scene++)
    {
        tone_scenes_capture(SCENE_PRESET, scene);
    }
    uint32_t changes = fake_system.param_changes;
    uint32_t requests = fake_system.preset_requests;
    int first = press_for_scene(press, 0);
    int second = press_for_scene(press, 0);
    int third = press_for_scene(press, 0);
    snprintf(text, sizeof(text), "%s, %u switches: one switch goes back and forth between two scenes", board, (unsigned)count);
    check((first + second == 1) && (first != second) && (third == first), text);
    check((fake_system.param_changes == changes) && (fake_system.preset_requests == requests), "and changes nothing else");

    solo_boost_set(false);
    usb_modify_parameter(TONEX_GLOBAL_MASTER_VOLUME, max_volume);
    press(1);
    snprintf(text, sizeof(text), "%s, %u switches: no Boost at full volume, and it tells so", board, (unsigned)count);
    check(!solo_boost_is_on() && (strcmp(fake_system.toast, "Volume is already at its maximum") == 0), text);
    usb_modify_parameter(TONEX_GLOBAL_MASTER_VOLUME, max_volume - 20.0f);
    press(1);
    bool is_on = solo_boost_is_on();
    press(1);
    snprintf(text, sizeof(text), "%s, %u switches: Boost on and off", board, (unsigned)count);
    check(is_on && !solo_boost_is_on(), text);

    if (count > 2)
    {
        int solo = press_for_scene(press, count - 1);
        int again = press_for_scene(press, count - 1);
        snprintf(text, sizeof(text), "%s, %u switches: a switch with one scene always loads it", board, (unsigned)count);
        check((solo == 2) && (again == 2), text);
        requests = fake_system.preset_requests;
        press(count - 2);
        control_drain();
        check((fake_system.preset_requests == requests + 1) && (fake_system.preset == SCENE_PRESET + 1), "the next preset beside the scenes");

        // the four switches of docs/Footswitch.md
        assign_switch(first_item, 0, 0, NEXT_CC, 0, 1);
        assign_switch(first_item, 1, 1, PREVIOUS_CC, 0, 1);
        assign_switch(first_item, 2, 2, SCENE_CC, 0, 1);
        assign_switch(first_item, 3, 3, SCENE_CC, 2, 2);
        control_drain();
        configure_switches();
        control_sync_preset_details(SCENE_PRESET, "NAME");
        control_drain();
        requests = fake_system.preset_requests;
        bool is_next = press_for_preset(press, 0) == SCENE_PRESET + 1;
        bool is_back = press_for_preset(press, 1) == SCENE_PRESET;
        snprintf(text, sizeof(text), "%s, %u switches: up and down by one preset", board, (unsigned)count);
        check(is_next && is_back && (fake_system.preset_requests == requests + 2), text);

        // the preset layout for switches 1 and 2, the scenes beside it
        control_set_config_item_int(layout_item, FOOTSWITCH_LAYOUT_1X2);
        assign_switch(first_item, 0, SWITCH_NOT_USED, 0, 0, 0);
        assign_switch(first_item, 1, SWITCH_NOT_USED, 0, 0, 0);
        control_drain();
        configure_switches();
        bool is_previous = press_for_preset(press, 0) == SCENE_PRESET - 1;
        is_back = press_for_preset(press, 1) == SCENE_PRESET;
        for (uint8_t scene = 0; scene < TONE_SCENE_COUNT; scene++)
        {
            tone_scenes_capture(SCENE_PRESET, scene);
        }
        bool has_scenes = (press_for_scene(press, 2) >= 0) && (press_for_scene(press, 3) == 2);
        snprintf(text, sizeof(text), "%s, %u switches: layout 1x2 with scenes on 3 and 4", board, (unsigned)count);
        check(is_previous && is_back && (fake_system.preset_requests == requests + 4) && has_scenes, text);
        control_set_config_item_int(layout_item, FOOTSWITCH_LAYOUT_DISABLED);
    }
    else
    {
        // the two switches of the 4.3B: one for the presets, one for the scenes
        assign_switch(first_item, 1, 1, NEXT_CC, 0, 1);
        control_drain();
        configure_switches();
        requests = fake_system.preset_requests;
        press(1);
        control_drain();
        check((fake_system.preset_requests == requests + 1) && (press_for_scene(press, 0) >= 0), "two switches: next preset and scene");
    }
    for (uint8_t effect = 0; effect < 4; effect++)
    {
        assign_switch(first_item, effect, SWITCH_NOT_USED, 0, 0, 0);
    }
    tone_scenes_clear(SCENE_PRESET);
    control_drain();
}
