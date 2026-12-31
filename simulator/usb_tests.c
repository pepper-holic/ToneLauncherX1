// Data from the pedal: a normal start, knobs of the pedal, lost and damaged data. Exit code 0 on success
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
static void* memmem(const void* data, size_t length, const void* wanted, size_t wanted_length)
{
    for (size_t offset = 0; offset + wanted_length <= length; offset++)
    {
        if (memcmp((const char*)data + offset, wanted, wanted_length) == 0)
        {
            return (char*)data + offset;
        }
    }
    return NULL;
}
#endif

// the static functions too
#include "../source/main/usb_tonex_one.c"
#include "usb_stubs.h"
#include "song_tests.h"

#define STATE_LENGTH    160
#define MAX_MESSAGE     4096
#define DAMAGED_ROUNDS  60000

static int failures;
static class_driver_t driver;
static uint8_t payload[MAX_MESSAGE];
static uint8_t packet[2 * MAX_MESSAGE + 8];

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static void run(int passes)
{
    for (int pass = 0; pass < passes; pass++)
    {
        usb_state.time_ms += 5;
        usb_tonex_one_handle(&driver);
    }
}

// in pieces, as the cable brings it
static void receive(const uint8_t* data, uint16_t length, uint16_t piece)
{
    for (uint16_t offset = 0; offset < length; offset += piece)
    {
        uint16_t count = (length - offset < piece) ? (length - offset) : piece;
        usb_state.receive(&data[offset], count, NULL);
        run(1);
    }
}

static uint16_t pack(uint16_t type, const uint8_t* data, uint16_t length)
{
    static uint8_t message[MAX_MESSAGE + 16];
    uint8_t header[] = {0xB9, 0x03, 0x81, type & 0xFF, type >> 8, 0x82, length & 0xFF, length >> 8, 0x80, 0x0B};

    memcpy(message, header, sizeof(header));
    memcpy(&message[sizeof(header)], data, length);
    return tonex_common_add_framing(message, sizeof(header) + length, packet);
}

static void send_message(uint16_t type, const uint8_t* data, uint16_t length)
{
    receive(packet, pack(type, data, length), 512);
}

static void send_state(uint8_t preset, uint16_t length)
{
    memset(payload, 0, sizeof(payload));
    if (length >= TONEX_STATE_OFFSET_END_SLOT_A_PRESET)
    {
        payload[length - TONEX_STATE_OFFSET_END_SLOT_C_PRESET] = preset;
        payload[length - TONEX_STATE_OFFSET_END_CURRENT_SLOT] = C;
    }
    send_message(0x0306, payload, length);
}

static uint16_t make_preset(uint8_t preset, float first_value)
{
    uint16_t length = 0;
    char name[33];

    memset(payload, 0, sizeof(payload));
    memcpy(&payload[10], ToneOnePresetByteMarker, sizeof(ToneOnePresetByteMarker));
    snprintf(name, sizeof(name), "Preset %d", preset + 1);
    memcpy(&payload[16], name, sizeof(name) - 1);
    memcpy(&payload[100], (uint8_t[]){0xBA, 0x03, 0xBA, 0x6D}, 4);
    length = 104;
    for (int index = 0; index < TONEX_PARAM_LAST; index++)
    {
        float value = first_value + index;
        payload[length] = 0x88;
        memcpy(&payload[length + 1], &value, sizeof(value));
        length += 5;
    }
    return length;
}

static void send_preset(uint8_t preset, float first_value)
{
    send_message(0x0304, payload, make_preset(preset, first_value));
}

static void send_knob(uint8_t index, float value)
{
    uint8_t data[] = {0xB9, 0x04, 0x02, index, 0, 0x88, 0, 0, 0, 0};

    memcpy(&data[6], &value, sizeof(value));
    send_message(0x0309, data, sizeof(data));
}

static void send_state_of(uint8_t preset)
{
    send_state(preset, STATE_LENGTH);
}

static float get_value(uint16_t index)
{
    tModellerParameter* params;
    tonex_params_get_locked_access(&params);
    float value = params[index].Value;
    tonex_params_release_locked_access();
    return value;
}

static void start_pedal(uint8_t preset)
{
    run(2);
    send_message(0x0002, payload, 4);
    send_state(preset, STATE_LENGTH);
    for (uint8_t index = 0; index < MAX_PRESETS_TONEX_ONE; index++)
    {
        send_preset(index, index);
    }
    // asked for one after the last name, and then for the current one
    send_preset(preset, 50);
    send_preset(preset, 100);
    run(5);
}

static void test_start(void)
{
    start_pedal(3);
    check(usb_state.is_synced && (usb_state.preset == 3), "starts, and shows the preset of the pedal");
    check((strcmp(usb_state.names[0], "Preset 1") == 0) && (strcmp(usb_state.names[19], "Preset 20") == 0), "all names in their places");
    check((get_value(0) == 100) && (get_value(TONEX_PARAM_LAST - 1) == 100 + TONEX_PARAM_LAST - 1), "all values of the preset");
}

static void test_pedal_knobs(void)
{
    uint32_t refreshes = usb_state.refreshes;
    uint32_t shown = usb_state.preset_shown;

    send_knob(5, 42);
    check(get_value(5) == 42, "a knob turned on the pedal keeps its new value");
    check(usb_state.refreshes > refreshes, "the screen follows the knob of the pedal");
    check(usb_state.preset_shown == shown, "a knob of the pedal doesn't load the preset again");
    send_knob(6, 7);
    check((get_value(5) == 42) && (get_value(6) == 7), "two knobs one after the other");

    check(tone_snapshot_start_restore(3), "undo is possible after knobs of the pedal");
    run(TONEX_PARAM_LAST + 5);
    check((get_value(5) == 105) && (get_value(6) == 106), "undo brings back the loaded tone");

    send_knob(5, NAN);
    check(get_value(5) == 105, "no number is refused");
}

static void test_long_name(void)
{
    const char* name = "Fender\xC2\xAE '68 Custom Deluxe Reverb";
    uint16_t length = make_preset(3, 100);

    memcpy(&payload[16], name, strlen(name));
    send_message(0x0304, payload, length);
    check((strlen(name) == 33) && (strcmp(preset_name, name) == 0), "the longest name is complete");
    send_preset(3, 100);
}

static void test_effect_reset(void)
{
    check(usb_state.origins == 1, "the first tones are saved once");
    send_knob(TONEX_PARAM_EQ_BASS, 9);
    send_knob(TONEX_PARAM_COMP_THRESHOLD, 9);
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_RESET_EFFECT, .Payload = TONE_EFFECT_EQ});
    run(TONEX_PARAM_LAST + 5);
    check(get_value(TONEX_PARAM_EQ_BASS) == 3 + TONEX_PARAM_EQ_BASS, "the EQ is as it was read at first");
    check(get_value(TONEX_PARAM_COMP_THRESHOLD) == 9, "Comp keeps its changes");
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_RESET_EFFECT, .Payload = TONE_EFFECT_ALL});
    run(TONEX_PARAM_LAST + 5);
    check((get_value(0) == 3) && (get_value(TONEX_PARAM_COMP_THRESHOLD) == 3 + TONEX_PARAM_COMP_THRESHOLD)
        && (get_value(TONEX_PARAM_LAST - 1) == 3 + TONEX_PARAM_LAST - 1), "then the whole preset is");

    send_knob(TONEX_PARAM_EQ_BASS, 8);
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_KEEP_TONE});
    run(5);
    send_knob(TONEX_PARAM_EQ_BASS, 2);
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_RESET_EFFECT, .Payload = TONE_EFFECT_EQ});
    run(TONEX_PARAM_LAST + 5);
    check(usb_state.is_kept_by_user && (get_value(TONEX_PARAM_EQ_BASS) == 8), "a tone that was saved is the one that comes back");
}

// a knob is turned while the names are read
static void test_knob_during_start(void)
{
    run(2);
    send_message(0x0002, payload, 4);
    send_state(3, STATE_LENGTH);
    for (uint8_t index = 0; index < MAX_PRESETS_TONEX_ONE; index++)
    {
        send_preset(index, index);
        if (index % 4 == 1)
        {
            send_knob(5, 1);
        }
    }
    send_preset(3, 50);
    send_preset(3, 100);
    run(5);
    check(usb_state.is_synced && (strcmp(usb_state.names[2], "Preset 3") == 0) && (strcmp(usb_state.names[19], "Preset 20") == 0),
        "names stay in their places if a knob is turned during the start");
}

static void test_wrong_lengths(void)
{
    for (uint16_t length = 0; length < STATE_LENGTH; length++)
    {
        send_state(3, length);
    }
    send_state(3, 513);
    send_state(3, 2000);
    check(TonexData->Message.PedalData.StateDataLength <= MAX_STATE_DATA, "a state that is too long is refused");
    check(TonexData->Message.PedalData.StateDataLength >= TONEX_STATE_OFFSET_START_COLORS, "a state that is too short is refused");

    send_state(200, STATE_LENGTH);
    send_preset(3, 100);
    check(usb_state.bad_presets == 0, "a preset number that doesn't exist is refused");

    // parameters cut off at the end of the buffer
    uint16_t full = make_preset(3, 100);
    memmove(&payload[TONEX_MAX_SHORT_PRESET_DATA - 10], &payload[100], 10);
    memset(&payload[100], 0, full);
    send_message(0x0304, payload, TONEX_MAX_SHORT_PRESET_DATA);
    memset(payload, 0, sizeof(payload));
    memcpy(&payload[TONEX_MAX_SHORT_PRESET_DATA - 6], ToneOnePresetByteMarker, 6);
    send_message(0x0304, payload, TONEX_MAX_SHORT_PRESET_DATA);
    check(true, "a preset that is cut off does no harm");
}

static void test_damage(void)
{
    srand(7);
    for (int round = 0; round < DAMAGED_ROUNDS; round++)
    {
        static const uint16_t Types[] = {0x0306, 0x0304, 0x0303, 0x0309, 0x0002, 0x0555};
        uint16_t length = make_preset(rand() % 25, (float)(rand() % 200));

        length = (rand() % 3 == 0) ? (rand() % 3200) : ((rand() % 2 == 0) ? (rand() % 220) : length);
        for (int change = rand() % 40; change > 0; change--)
        {
            payload[rand() % (length + 1)] = (uint8_t)((rand() % 3 == 0) ? 0x88 : ((rand() % 3 == 0) ? 0xB9 : rand()));
        }
        uint16_t size = pack(Types[rand() % 6], payload, length);
        if (rand() % 4 == 0)
        {
            // a byte lost or changed on the way
            packet[rand() % size] = (uint8_t)rand();
            size -= rand() % 3;
        }
        if (rand() % 10 == 0)
        {
            usb_commands_add(&(tUSBMessage){(uint8_t)(rand() % 13), (uint32_t)(rand() % 140), (float)(rand() % 100)});
        }
        usb_state.send_fails = rand() % 20 == 0;
        receive(packet, size, (rand() % 5 == 0) ? 64 : 4096);
        usb_state.time_ms += (rand() % 50 == 0) ? 6000 : 0;
    }
    usb_state.send_fails = false;
    check(usb_state.bad_presets == 0, "damaged messages never show a preset that doesn't exist");

    bool is_finite = true;
    for (uint16_t index = 0; index < TONEX_GLOBAL_LAST; index++)
    {
        is_finite &= isfinite(get_value(index)) != 0;
    }
    check(is_finite, "all values are numbers after damaged messages");

    // silence, then the pedal answers again
    usb_commands_clear();
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    usb_state.is_synced = false;
    start_pedal(7);
    check(usb_state.is_synced && (usb_state.preset == 7) && (get_value(0) == 100), "works again after connecting it again");
    check((usb_state.locks == 0) && (usb_state.lock_errors == 0), "all locks are given back");
}

static tToneMemoryResult get_question(void)
{
    uint16_t preset;
    return tone_memory_get_question(&preset);
}

static void answer(uint16_t preset, uint8_t value)
{
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_ANSWER_TONE_SYNC, .Payload = ((uint32_t)preset << 8) | value});
    run(2);
}

static void test_tone_sync(void)
{
    tone_memory_load();
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    start_pedal(3);
    check(get_question() == TONE_MEMORY_SAME, "nothing to ask at the first start");
    send_knob(5, 42);
    run(1000);
    check(usb_state.memory_saves > 0, "a knob of the pedal is remembered");
    send_state(3, STATE_LENGTH);
    send_preset(3, 100);
    check(get_question() == TONE_MEMORY_SAME, "no question when the preset is sent again");
    run(100);

    send_state(4, STATE_LENGTH);
    send_preset(3, 100);
    check(get_question() == TONE_MEMORY_SAME, "details of the preset before are not compared");
    send_preset(4, 4);
    run(100);
    send_state(3, STATE_LENGTH);
    send_preset(3, 300);
    check(get_question() == TONE_MEMORY_DIFFERENT, "a preset that was changed is noticed when it is selected");
    answer(3, TONE_ANSWER_CONTROLLER);
    run(TONEX_PARAM_LAST + 5);
    check((get_value(5) == 105) && (get_value(0) == 100) && (get_question() == TONE_MEMORY_SAME), "the tone of the controller is sent to the pedal");

    send_state(4, STATE_LENGTH);
    send_preset(4, 200);
    answer(4, TONE_ANSWER_CONTROLLER);
    uint32_t sent = usb_state.sent_count;
    send_state(5, STATE_LENGTH);
    run(20);
    check(!tone_snapshot_is_restoring() && (usb_state.sent_count - sent < 10), "sending stops when another preset is selected on the pedal");
}

static void test_quick_change(void)
{
    float values[TONEX_PARAM_LAST];

    send_state(3, STATE_LENGTH);
    send_preset(3, 100);
    run(100);
    send_knob(5, 42);
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_SET_PRESET, .Payload = 4});
    run(1);
    send_state(4, STATE_LENGTH);
    send_preset(4, 4);
    check(tone_memory_get(3, values) && (values[5] == 42), "a knob turned right before the preset is changed is remembered");

    send_state(3, STATE_LENGTH);
    send_preset(3, 100);
    tone_sync_answer(3, TONE_ANSWER_PEDAL, 3);
    run(100);
    send_knob(5, 43);
    send_state(4, STATE_LENGTH);
    check(tone_memory_get(3, values) && (values[5] == 43), "also when it is changed on the pedal");

    send_preset(4, 4);
    run(1000);
    uint32_t saves = usb_state.memory_saves;
    send_knob(5, 44);
    usb_tonex_one_deinit();
    check(usb_state.memory_saves == saves + 1, "and when the pedal is unplugged");
    usb_tonex_one_init(&driver);
}

// the pedal is slow, and a knob is turned all the time
static void test_waiting_commands(void)
{
    tUSBMessage taken;

    usb_commands_clear();
    bool is_added = true;
    for (int turn = 0; turn < 1000; turn++)
    {
        for (uint32_t index = 0; index < TONEX_GLOBAL_LAST; index++)
        {
            is_added &= usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_MODIFY_PARAMETER, .Payload = index, .PayloadFloat = (float)turn});
        }
    }
    bool is_last = is_added && (usb_commands_waiting() == TONEX_GLOBAL_LAST);
    while (usb_commands_take(&taken))
    {
        is_last &= taken.PayloadFloat == 999;
    }
    check(is_last, "the last value of each knob is never lost");

    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_MODIFY_PARAMETER, .Payload = 5, .PayloadFloat = 1});
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_SET_PRESET, .Payload = 5});
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_SET_PRESET, .Payload = 6});
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_MODIFY_PARAMETER, .Payload = 5, .PayloadFloat = 2});
    bool is_ordered = usb_commands_take(&taken) && (taken.PayloadFloat == 1);
    is_ordered &= usb_commands_take(&taken) && (taken.Command == USB_COMMAND_SET_PRESET) && (taken.Payload == 6);
    is_ordered &= usb_commands_take(&taken) && (taken.PayloadFloat == 2) && !usb_commands_take(&taken);
    check(is_ordered, "a value stays with its preset, and only the last of several presets is loaded");

    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_MODIFY_PARAMETER, .Payload = TONEX_GLOBAL_BPM, .PayloadFloat = 100});
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_MODIFY_PARAMETER, .Payload = TONEX_GLOBAL_TEMPO_SOURCE, .PayloadFloat = 1});
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_MODIFY_PARAMETER, .Payload = TONEX_GLOBAL_BPM, .PayloadFloat = 120});
    is_ordered = usb_commands_take(&taken) && (taken.Payload == TONEX_GLOBAL_TEMPO_SOURCE)
        && usb_commands_take(&taken) && (taken.PayloadFloat == 120) && !usb_commands_take(&taken);
    check(is_ordered, "a tempo stays behind the change of its source");
    usb_commands_clear();

    uint32_t added = 0;
    while (usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_RESTORE_TONE}))
    {
        added++;
    }
    check((added >= TONEX_GLOBAL_LAST) && (usb_commands_waiting() == added), "too many commands are refused");
    usb_commands_clear();
    check(!usb_commands_take(&taken), "nothing is left for a pedal that was plugged in again");
}

static void command(uint8_t kind, uint32_t value, float number)
{
    usb_commands_add(&(tUSBMessage){.Command = kind, .Payload = value, .PayloadFloat = number});
    run(1);
}

static uint8_t get_state_byte(uint16_t offset_from_end)
{
    return TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - offset_from_end];
}

static void test_globals(void)
{
    start_pedal(3);
    run(100);
    usb_state.toggle_bypass = 1;
    command(USB_COMMAND_SET_PRESET, 3, 0);
    check(get_state_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 1, "the same preset again switches to bypass, if it is set like this");
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BPM, 120);
    check(get_state_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 1, "the tempo doesn't change the bypass");
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BYPASS, 0);
    check(get_state_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 0, "bypass off");
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BYPASS, 1);
    check(get_state_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 1, "bypass on");
    usb_state.toggle_bypass = 0;

    const uint16_t globals[] = {TONEX_GLOBAL_BPM, TONEX_GLOBAL_INPUT_TRIM, TONEX_GLOBAL_MASTER_VOLUME};
    bool is_told = true;
    for (int index = 0; index < 3; index++)
    {
        usb_state.toast[0] = 0;
        usb_state.send_fails = true;
        command(USB_COMMAND_MODIFY_PARAMETER, globals[index], 1);
        is_told &= usb_state.toast[0] != 0;
        usb_state.send_fails = false;
    }
    check(is_told, "a setting of the pedal that doesn't arrive is told too");
    usb_state.toast[0] = 0;
    usb_state.failures_left = 3;
    command(USB_COMMAND_SET_AB_SLOTS, (5 << 8) | 6, 0);
    check(usb_state.toast[0] != 0, "also a change of the slots");
    send_state(3, STATE_LENGTH);
    send_preset(3, 100);
}

// the pedal doesn't take a message
static void test_failed_sending(void)
{
    float values[TONEX_PARAM_LAST];

    tone_memory_load();
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    start_pedal(3);
    run(100);

    uint32_t sent = usb_state.sent_count;
    usb_state.failures_left = 1;
    command(USB_COMMAND_MODIFY_PARAMETER, 5, 42);
    check((usb_state.sent_count == sent + 2) && (get_value(5) == 42), "a value that didn't arrive is sent again");

    usb_state.toast[0] = 0;
    usb_state.send_fails = true;
    uint32_t refreshes = usb_state.refreshes;
    command(USB_COMMAND_MODIFY_PARAMETER, 5, 50);
    check(get_value(5) == 42, "a value that never arrives isn't shown as the one of the pedal");
    check((usb_state.refreshes > refreshes) && (usb_state.toast[0] != 0), "the knob goes back, with a message");
    usb_state.send_fails = false;

    // undo, one value fails for a moment
    send_knob(6, 7);
    usb_state.failures_left = 1;
    command(USB_COMMAND_RESTORE_TONE, 0, 0);
    run(TONEX_PARAM_LAST + 5);
    check((get_value(5) == 105) && (get_value(6) == 106), "a tone arrives completely after a failure");

    // the tone of the controller can't be sent. It has to stay, to be sent the next time
    run(1000);
    send_state(4, STATE_LENGTH);
    send_preset(4, 4);
    run(100);
    send_state(3, STATE_LENGTH);
    send_preset(3, 300);
    usb_state.send_fails = true;
    answer(3, TONE_ANSWER_CONTROLLER);
    run(TONEX_PARAM_LAST + 5);
    check(!tone_snapshot_is_restoring() && (get_value(5) == 305), "sending stops if nothing arrives");
    usb_state.send_fails = false;
    run(1000);
    check(tone_memory_get(3, values) && (values[5] == 105), "the tone that wasn't sent is still remembered");

    // another preset can't be selected
    send_state(4, STATE_LENGTH);
    send_preset(4, 4);
    run(100);
    usb_state.toast[0] = 0;
    usb_state.failures_left = 3;
    sent = usb_state.sent_count;
    command(USB_COMMAND_SET_PRESET, 7, 0);
    check((usb_state.sent_count > sent + 3) && (usb_state.toast[0] != 0), "asks the pedal which preset it is, if the change didn't arrive");
    send_state(4, STATE_LENGTH);
    send_preset(4, 4);
    check((usb_state.preset == 4) && (usb_tonex_one_get_current_active_preset() == 4), "and stays at the one of the pedal");
}

#include "usb_change_tests.c"

int main(int argc, char** argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    tonex_params_init();
    tone_backup_load();
    tone_origin_load();
    tonex_common_preallocate_memory();
    // touched before the pedal was there: a knob has no tone yet, but the preset is meant
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_MODIFY_PARAMETER, .Payload = 0, .PayloadFloat = 42});
    usb_commands_add(&(tUSBMessage){.Command = USB_COMMAND_SET_PRESET, .Payload = 3});
    usb_tonex_one_init(&driver);
    check(usb_commands_waiting() == 1, "a knob that was turned before the pedal was there doesn't change its tone");
    test_start();
    test_pedal_knobs();
    test_long_name();
    test_effect_reset();
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    test_knob_during_start();
    test_tone_sync();
    test_quick_change();
    test_waiting_commands();
    test_failed_sending();
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    test_globals();
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    test_changes();
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    start_pedal(3);
    test_songs(&(tSongTools){send_state_of, send_preset, run, check});
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    start_pedal(3);
    test_wrong_lengths();
    test_damage();
    usb_tonex_one_deinit();
    tonex_common_release_memory();
    tonex_common_release_memory();          // nothing is left to give back
    printf("%d failures\n", failures);
    return failures ? 1 : 0;
}
