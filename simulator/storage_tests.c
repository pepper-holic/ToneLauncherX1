// Settings that can't be read or written, and saves while the control task is busy. Part of control_tests.c
#define TOO_LONG    900

static size_t get_stored(const char* key, uint8_t* data, size_t length)
{
    nvs_handle_t handle;

    nvs_open("storage", NVS_READONLY, &handle);
    return (nvs_get_blob(handle, key, data, &length) == ESP_OK) ? length : 0;
}

static void store(const char* key, const void* data, size_t length)
{
    nvs_handle_t handle;

    nvs_open("storage", NVS_READWRITE, &handle);
    nvs_set_blob(handle, key, data, length);
}

static void test_unreadable_settings(void)
{
    static const char* Keys[] = {NVS_USERDATA_BT_CONF, NVS_USERDATA_SMIDI_CONF, NVS_USERDATA_GENERAL_CONF, NVS_USERDATA_WIFI_CONF, NVS_USERDATA_FOOTSW_CONF,
        NVS_USERDATA_PRESET_ORDER_CONF, NVS_USERDATA_SKIN_CONF, NVS_USERDATA_PC_MAP_CONF, NVS_USERDATA_LCD_PANEL_CONF, NVS_USERDATA_SX1509_ADDRESS};
    static uint8_t newer[TOO_LONG];
    static uint8_t stored[TOO_LONG];
    bool is_kept = true;
    bool is_stored = true;

    start_fresh();
    for (size_t index = 0; index < sizeof(Keys) / sizeof(Keys[0]); index++)
    {
        is_stored &= get_stored(Keys[index], stored, sizeof(stored)) > 0;
    }
    check(is_stored, "an empty board stores its defaults");

    // a newer version has stored more than this one knows
    memset(newer, 1, sizeof(newer));
    for (size_t index = 0; index < sizeof(Keys) / sizeof(Keys[0]); index++)
    {
        store(Keys[index], newer, sizeof(newer));
    }
    restart_board();
    for (size_t index = 0; index < sizeof(Keys) / sizeof(Keys[0]); index++)
    {
        is_kept &= get_stored(Keys[index], stored, sizeof(stored)) == sizeof(newer);
    }
    check(is_kept, "settings that can't be read are not overwritten");
    check((control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL) <= 16) && is_order_complete(), "the defaults are used meanwhile");
}

static void test_migration(void)
{
    static tLegacyConfigData legacy;
    static uint8_t stored[sizeof(legacy)];
    char text[MAX_WIFI_SSID_PW];

    start_fresh();
    fake_nvs_clear();
    memset(&legacy, 0, sizeof(legacy));
    legacy.MidiChannel = 7;
    legacy.GeneralLoopAround = 1;
    strcpy(legacy.WifiSSID, "Studio");
    for (int index = 0; index < LEGACY_CONFIG_USER_COUNT; index++)
    {
        legacy.PresetOrder[index] = index;
    }
    store(NVS_USERDATA_NAME, &legacy, sizeof(legacy));
    fake_nvs_fails = true;
    restart_board();
    fake_nvs_fails = false;
    check(get_stored(NVS_USERDATA_NAME, stored, sizeof(stored)) > 0, "the settings of an old version stay if the new ones can't be stored");
    restart_board();
    control_get_config_item_string(CONFIG_ITEM_WIFI_SSID, text);
    check((control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL) == 7) && (control_get_config_item_int(CONFIG_ITEM_LOOP_AROUND) == 1)
        && (strcmp(text, "Studio") == 0), "and are taken over at the next start");
    check(get_stored(NVS_USERDATA_NAME, stored, sizeof(stored)) == 0, "then the old ones are removed");
    restart_board();
    check(control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL) == 7, "the new ones are still there after that");
}

static void fill_queue(void)
{
    tControlMessage message = {.Event = EVENT_UPDATE_FOOTSWITCH_LEDS};

    while (xQueueSend(control_input_queue, &message, 0) == pdPASS)
    {
    }
}

static void test_busy_saves(void)
{
    uint8_t stored[200];

    start_fresh();
    fill_queue();
    preset_favorites_set(4, true);
    control_request_save_favorites();
    for (int count = 0; count < 100; count++)
    {
        control_request_save_boost();
    }
    control_request_language(LANGUAGE_ENGLISH);
    control_drain();
    check(get_stored("favorites", stored, sizeof(stored)) > 0, "favorites are saved, though the queue was full");
    check(fake_system.restarts == 1, "and the language is changed");
    ui_language_save(LANGUAGE_KOREAN);

    start_fresh();
    fill_queue();
    preset_favorites_set(4, true);
    control_request_save_favorites();
    tControlMessage message = {.Event = EVENT_SAVE_USER_DATA, .Value = 1};
    process_control_command(&message);
    check((fake_system.restarts == 1) && (get_stored("favorites", stored, sizeof(stored)) > 0), "also right before a restart");
    control_drain();
}

static void test_storage(void)
{
    test_unreadable_settings();
    test_migration();
    test_busy_saves();
}
