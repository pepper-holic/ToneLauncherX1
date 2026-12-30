// Changing the preset, and what happens when a message is lost. Part of usb_tests.c

// what the last state message told the pedal
static uint8_t get_sent_byte(uint16_t offset_from_end)
{
    static uint8_t plain[2 * MAX_STATE_DATA];
    uint16_t count = 0;

    for (size_t index = 1; (index < usb_state.sent_length) && (usb_state.sent[index] != 0x7E) && (count < sizeof(plain)); index++)
    {
        bool is_escaped = usb_state.sent[index] == 0x7D;
        index += is_escaped;
        plain[count++] = usb_state.sent[index] ^ (is_escaped ? 0x20 : 0);
    }
    return plain[count - 2 - offset_from_end];          // the checksum comes last
}

static void answer_preset(uint8_t preset)
{
    send_state(preset, STATE_LENGTH);
    send_preset(preset, preset);
    run(2);
}

static void start_at(uint8_t preset)
{
    usb_state.toggle_bypass = 0;
    answer_preset(preset);
    usb_state.toast[0] = 0;
}

static void test_change_and_global(void)
{
    const uint16_t globals[] = {TONEX_GLOBAL_BYPASS, TONEX_GLOBAL_BPM, TONEX_GLOBAL_INPUT_TRIM, TONEX_GLOBAL_CABSIM_BYPASS,
        TONEX_GLOBAL_TEMPO_SOURCE, TONEX_GLOBAL_TUNING_REFERENCE, TONEX_GLOBAL_DIRECT_MONITOR};
    bool is_kept = true;

    for (int index = 0; index < 7; index++)
    {
        start_at(3);
        command(USB_COMMAND_SET_PRESET, 7, 0);
        command(USB_COMMAND_MODIFY_PARAMETER, globals[index], 1);
        is_kept &= get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_C_PRESET) == 7;
    }
    check(is_kept, "a setting right after a preset change doesn't bring back the old preset");

    // the answer to the first change comes after the second
    command(USB_COMMAND_SET_PRESET, 8, 0);
    send_state(7, STATE_LENGTH);
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BYPASS, 1);
    check(get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_C_PRESET) == 8, "also when presets are changed quickly");
    answer_preset(8);

    // the change doesn't arrive
    usb_state.failures_left = 3;
    command(USB_COMMAND_SET_PRESET, 9, 0);
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BYPASS, 1);
    check(get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_C_PRESET) == 8, "a preset that didn't arrive isn't selected later by a setting");
    answer_preset(8);
    // the pedal was changed by foot
    answer_preset(5);
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BYPASS, 1);
    check(get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_C_PRESET) == 5, "a preset chosen on the pedal stays too");
}

static void test_double_press(void)
{
    start_at(3);
    usb_state.toggle_bypass = 1;
    command(USB_COMMAND_SET_PRESET, 7, 0);
    command(USB_COMMAND_SET_PRESET, 3, 0);
    check((get_sent_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 0) && (get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_C_PRESET) == 3),
        "there and back quickly is no double press");
    command(USB_COMMAND_SET_PRESET, 3, 0);
    check(get_sent_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 1, "a quick double press switches to bypass");
    command(USB_COMMAND_SET_PRESET, 3, 0);
    check(get_sent_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 0, "and once more switches back");
    start_at(3);
}

static void test_lost_answer(void)
{
    start_at(9);
    command(USB_COMMAND_SET_PRESET, 12, 0);
    uint32_t sent = usb_state.sent_count;
    run(100);
    check(usb_state.sent_count == sent, "a slow pedal gets its time");
    run(300);
    check(usb_state.sent_count == sent + 1, "without an answer, the state is asked for again");
    send_state(12, STATE_LENGTH);
    check(usb_state.sent_count == sent + 2, "then the tone");
    send_preset(12, 12);
    check((usb_state.preset == 12) && (get_value(0) == 12), "and the screen shows the new preset");
    run(4000);
    check((usb_state.sent_count == sent + 2) && (usb_state.toast[0] == 0), "nothing more is asked after that");

    // only the tone is lost
    command(USB_COMMAND_SET_PRESET, 13, 0);
    send_state(13, STATE_LENGTH);
    run(400);
    answer_preset(13);
    check(usb_state.preset == 13, "a lost tone is asked for again too");

    // the pedal has stayed at its preset
    command(USB_COMMAND_SET_PRESET, 14, 0);
    run(400);
    answer_preset(13);
    sent = usb_state.sent_count;
    run(4000);
    check((usb_state.preset == 13) && (usb_state.sent_count == sent), "a change that got lost ends at the preset of the pedal");

    // nothing comes at all
    command(USB_COMMAND_SET_PRESET, 14, 0);
    sent = usb_state.sent_count;
    run(4000);
    check((usb_state.sent_count == sent + CHANGE_ATTEMPTS) && (usb_state.toast[0] != 0), "asking ends after some attempts, with a message");
    start_at(13);
    sent = usb_state.sent_count;
    run(4000);
    check(usb_state.sent_count == sent, "a preset chosen on the pedal needs no question");
    command(USB_COMMAND_SET_PRESET, 13, 0);
    sent = usb_state.sent_count;
    run(4000);
    check(usb_state.sent_count == sent, "nor the same preset again");
}

static void test_load_into_slot(void)
{
    start_at(9);
    usb_state.toggle_bypass = 1;
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BYPASS, 1);
    TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_STOMP_MODE] = 0;
    command(USB_COMMAND_LOAD_PRESET_TO_SLOT_A, 5, 0);
    check((get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_A_PRESET) == 5) && (get_sent_byte(TONEX_STATE_OFFSET_END_CURRENT_SLOT) == C)
        && (get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_C_PRESET) == 9), "loading into slot A leaves the active preset");
    check(usb_tonex_one_get_current_active_preset() == 9, "also here");
    check(get_sent_byte(TONEX_STATE_OFFSET_END_BYPASS_MODE) == 1, "and the bypass");
    check(TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_STOMP_MODE] == 0, "and the mode of the pedal");
    command(USB_COMMAND_LOAD_PRESET_TO_SLOT_B, 6, 0);
    check((get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_B_PRESET) == 6) && (get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_A_PRESET) == 5), "slot B too");

    // into the slot that is heard
    memset(payload, 0, sizeof(payload));
    payload[STATE_LENGTH - TONEX_STATE_OFFSET_END_SLOT_A_PRESET] = 5;
    payload[STATE_LENGTH - TONEX_STATE_OFFSET_END_CURRENT_SLOT] = A;
    send_message(0x0306, payload, STATE_LENGTH);
    send_preset(5, 5);
    command(USB_COMMAND_LOAD_PRESET_TO_SLOT_A, 4, 0);
    uint32_t sent = usb_state.sent_count;
    run(400);
    check(usb_state.sent_count == sent + 1, "into the slot that is heard is a preset change, with its answer");
    check(usb_state.toast[0] == 0, "without a message");
    command(USB_COMMAND_LOAD_PRESET_TO_SLOT_A, 40, 0);
    check(usb_state.sent_count == sent + 1, "a preset that doesn't exist is refused");

    // it doesn't arrive: what the pedal still plays is read again, so that undo works
    memset(payload, 0, sizeof(payload));
    payload[STATE_LENGTH - TONEX_STATE_OFFSET_END_SLOT_A_PRESET] = 5;
    payload[STATE_LENGTH - TONEX_STATE_OFFSET_END_CURRENT_SLOT] = A;
    send_message(0x0306, payload, STATE_LENGTH);
    send_preset(5, 5);
    check(tone_snapshot_start_restore(5), "the tone can be undone");
    tone_snapshot_stop();
    usb_state.failures_left = 3;
    sent = usb_state.sent_count;
    command(USB_COMMAND_LOAD_PRESET_TO_SLOT_A, 4, 0);
    memset(payload, 0, sizeof(payload));
    payload[STATE_LENGTH - TONEX_STATE_OFFSET_END_SLOT_A_PRESET] = 5;
    payload[STATE_LENGTH - TONEX_STATE_OFFSET_END_CURRENT_SLOT] = A;
    send_message(0x0306, payload, STATE_LENGTH);
    check(usb_state.sent_count - sent == 5, "after three failed attempts the state and the tone are asked for");
    send_preset(5, 5);
    check(tone_snapshot_start_restore(5), "and the tone can still be undone");
    tone_snapshot_stop();

    // back to the preset before, while another one is on its way
    command(USB_COMMAND_LOAD_PRESET_TO_SLOT_A, 4, 0);
    command(USB_COMMAND_LOAD_PRESET_TO_SLOT_A, 5, 0);
    check(preset_change.preset == 5, "there and back quickly waits for the last one");
    start_at(3);
}

static void test_lost_tempo(void)
{
    start_at(3);
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_TEMPO_SOURCE, 1);
    usb_state.toast[0] = 0;
    usb_state.failures_left = 3;
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_BPM, 133);
    check(usb_state.toast[0] != 0, "a tempo of the preset that doesn't arrive is told");
    start_at(3);
}

static void test_commands_during_start(void)
{
    usb_tonex_one_deinit();
    usb_tonex_one_init(&driver);
    run(2);
    send_message(0x0002, payload, 4);
    send_state(3, STATE_LENGTH);
    send_preset(0, 0);
    uint32_t sent = usb_state.sent_count;
    command(USB_COMMAND_SET_PRESET, 6, 0);
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_PARAM_CABINET_TYPE, TONEX_CABINET_DISABLED);
    run(5);
    check((usb_state.sent_count == sent) && (usb_commands_waiting() == 2), "a preset chosen while the names are read waits");
    for (uint8_t index = 1; index < MAX_PRESETS_TONEX_ONE; index++)
    {
        send_preset(index, index);
    }
    send_preset(3, 50);
    sent = usb_state.sent_count;
    send_preset(3, 100);
    run(5);
    check(get_value(TONEX_PARAM_CABINET_TYPE) != TONEX_CABINET_DISABLED, "a knob turned before the first tone is known changes nothing");
    check((usb_commands_waiting() == 0) && (get_sent_byte(TONEX_STATE_OFFSET_END_SLOT_C_PRESET) == 6), "and is selected afterwards");
    answer_preset(6);
    check((usb_state.preset == 6) && (strcmp(usb_state.names[6], "Preset 7") == 0), "with all names in their places");
}

static void test_boost_not_sent(void)
{
    tModellerParameter* params;

    tonex_params_get_locked_access(&params);
    params[TONEX_GLOBAL_MASTER_VOLUME].Value = -10;
    tonex_params_release_locked_access();
    check(solo_boost_set(true) && solo_boost_is_on(), "Boost is switched on");
    usb_state.failures_left = 3;
    command(USB_COMMAND_MODIFY_PARAMETER, TONEX_GLOBAL_MASTER_VOLUME, -7);
    check(!solo_boost_is_on(), "its lamp goes off again if the volume doesn't arrive");
}

static void test_changes(void)
{
    start_pedal(3);
    test_change_and_global();
    test_double_press();
    test_lost_answer();
    test_load_into_slot();
    test_lost_tempo();
    test_commands_during_start();
    test_boost_not_sent();
}
