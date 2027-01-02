// Settings, stored data, the way through the presets and the backup of the web page. Exit code 0 on success
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nvs.h"

// the static functions too
#include "../source/main/control.c"
#include "control_stubs.h"

#define PRESETS         20
#define DAMAGED_ROUNDS  3000

static int failures;

void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}


bool control_step(void)
{
    tControlMessage message;

    if (xQueueReceive(control_input_queue, &message, 0) != pdPASS)
    {
        handle_kept_requests();
        return false;
    }
    process_control_command(&message);
    return true;
}

void control_drain(void)
{
    while (control_step())
    {
    }
}

void restart_board(void)
{
    control_drain();
    memset(&fake_system, 0, sizeof(fake_system));
    fake_system.preset = FAKE_NO_PRESET;
    fake_system.scene = -1;
    tonex_params_init();
    control_load_config();
    control_init();
}

void start_fresh(void)
{
    fake_nvs_fails = false;
    fake_nvs_clear();
    restart_board();
}

static void show_preset(uint16_t preset, const char* name)
{
    control_set_usb_status(1);
    control_sync_preset_details(preset, (char*)name);
    control_drain();
}

static bool is_string_item(uint32_t item)
{
    return (item == CONFIG_ITEM_BT_CUSTOM_NAME) || (item == CONFIG_ITEM_WIFI_SSID) || (item == CONFIG_ITEM_WIFI_PASSWORD)
        || (item == CONFIG_ITEM_MDNS_NAME) || (item == CONFIG_ITEM_BT_PERIPHERAL_NAME);
}

static uint32_t get_other_value(uint32_t item)
{
    switch (item)
    {
        case CONFIG_ITEM_INT_LCD_PANEL_PIXEL_CLOCK: return 160;
        case CONFIG_ITEM_INT_LCD_PANEL_PORCH:       return 20;
        case CONFIG_ITEM_SX1509_ADDRESS:            return SX1509_ADDRESS_3E;
        case CONFIG_ITEM_MIDI_CHANNEL:              return 7;
        default:                                    return control_get_config_item_int(item) ? 0 : 1;
    }
}

static void test_settings(void)
{
    static uint32_t wanted[CONFIG_ITEM_TONE_SYNC + 1];
    char text[MAX_WIFI_SSID_PW];
    char long_name[MAX_WIFI_SSID_PW];
    bool is_kept = true;

    start_fresh();
    check((control_get_config_item_int(CONFIG_ITEM_BT_MODE) == BT_MODE_CENTRAL) && (control_get_config_item_int(CONFIG_ITEM_MV_CHOC_ENABLE) == 1)
        && (control_get_config_item_int(CONFIG_ITEM_EXT_FOOTSW_EFFECT8_SW) == SWITCH_NOT_USED), "a new board searches for a Chocolate, without other footswitches");

    memset(long_name, 'x', sizeof(long_name));
    long_name[sizeof(long_name) - 1] = 0;
    for (uint32_t item = 0; item <= CONFIG_ITEM_TONE_SYNC; item++)
    {
        if (is_string_item(item))
        {
            control_set_config_item_string(item, long_name);
        }
        else
        {
            wanted[item] = get_other_value(item);
            control_set_config_item_int(item, wanted[item]);
        }
    }
    control_save_user_data(1);
    control_drain();
    check((fake_system.restarts == 1) && (fake_system.lost_messages == 0), "all settings are saved, then it restarts");

    restart_board();
    for (uint32_t item = 0; item <= CONFIG_ITEM_TONE_SYNC; item++)
    {
        if (is_string_item(item))
        {
            memset(text, 0, sizeof(text));
            control_get_config_item_string(item, text);
            is_kept &= (strlen(text) > 20) && (strspn(text, "x") == strlen(text));
        }
        else if (control_get_config_item_int(item) != wanted[item])
        {
            printf("item %u: %u, not %u\n", (unsigned)item, (unsigned)control_get_config_item_int(item), (unsigned)wanted[item]);
            is_kept = false;
        }
    }
    check(is_kept, "every setting is the same after the restart, long names are cut");

    fake_nvs_fails = true;
    control_save_user_data(1);
    control_drain();
    check((fake_system.restarts == 0) && (strcmp(fake_system.toast, "Not saved") == 0), "no restart when the settings can't be saved");
    fake_nvs_fails = false;
}

static bool is_order_complete(void)
{
    uint8_t seen[MAX_SUPPORTED_PRESETS] = {0};

    for (uint32_t index = 0; index < PRESETS; index++)
    {
        uint8_t preset = control_get_preset_order()[index];
        if ((preset >= PRESETS) || seen[preset]++)
        {
            return false;
        }
    }
    return true;
}

static void test_damaged_storage(void)
{
    static const char* Keys[] = {NVS_USERDATA_BT_CONF, NVS_USERDATA_SMIDI_CONF, NVS_USERDATA_GENERAL_CONF, NVS_USERDATA_WIFI_CONF, NVS_USERDATA_FOOTSW_CONF,
        NVS_USERDATA_PRESET_ORDER_CONF, NVS_USERDATA_SKIN_CONF, NVS_USERDATA_PC_MAP_CONF, NVS_USERDATA_LCD_PANEL_CONF, NVS_USERDATA_SX1509_ADDRESS, "favorites", "setlist", "ut3"};
    static uint8_t data[600];
    char text[MAX_WIFI_SSID_PW];
    bool is_sane = true;
    bool is_order_right = true;
    nvs_handle_t handle;

    srand(5);
    for (int round = 0; round < DAMAGED_ROUNDS; round++)
    {
        start_fresh();
        nvs_open("storage", NVS_READWRITE, &handle);
        for (int count = 0; count < 3; count++)
        {
            size_t length = rand() % sizeof(data);
            for (size_t index = 0; index < length; index++)
            {
                data[index] = (uint8_t)((round % 3 == 0) ? rand() % PRESETS : rand());
            }
            nvs_set_blob(handle, Keys[rand() % (sizeof(Keys) / sizeof(Keys[0]))], data, length);
        }
        restart_board();
        control_get_config_item_string(CONFIG_ITEM_WIFI_SSID, text);
        control_get_config_item_string(CONFIG_ITEM_BT_CUSTOM_NAME, text);
        show_preset(3, "NAME");
        is_sane &= (control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL) <= 16) && (control_get_config_item_int(CONFIG_ITEM_BT_MODE) <= BT_MODE_PERIPHERAL)
            && (control_get_config_item_int(CONFIG_ITEM_INT_LCD_PANEL_PIXEL_CLOCK) <= LCD_PANEL_CONFIG_PIXEL_CLOCK_MAX)
            && SX1509_IsAddressValid(control_get_config_item_int(CONFIG_ITEM_SX1509_ADDRESS)) && (setlist_get_count() <= SETLIST_MAX)
            && (control_get_config_item_int(CONFIG_ITEM_TONE_SYNC) < TONE_SYNC_LAST);
        for (uint8_t index = 0; index < setlist_get_count(); index++)
        {
            is_sane &= setlist_get(index) < MAX_SUPPORTED_PRESETS;
        }
        is_order_right &= is_order_complete();
    }
    check(is_sane, "damaged settings are replaced by usable ones");
    check(is_order_right, "every preset can be reached after the order was damaged");
}

static void test_damaged_general(void)
{
    uint8_t data[sizeof(tGeneralConfig)];
    nvs_handle_t handle;

    start_fresh();
    memset(data, 0xFF, sizeof(data));
    nvs_open("storage", NVS_READWRITE, &handle);
    nvs_set_blob(handle, NVS_USERDATA_GENERAL_CONF, data, sizeof(data));
    restart_board();
    check(control_get_config_item_int(CONFIG_ITEM_LOOP_AROUND) == 1, "the damaged general settings were read");
    check(control_get_config_item_int(CONFIG_ITEM_TONE_SYNC) == TONE_SYNC_ASK, "an unknown choice for different tones becomes Ask");
}

static void test_steps(void)
{
    uint8_t order[MAX_SUPPORTED_PRESETS];

    start_fresh();
    control_request_preset_up();
    control_drain();
    check(fake_system.preset == FAKE_NO_PRESET, "nothing is asked for without the pedal");

    for (int index = 0; index < MAX_SUPPORTED_PRESETS; index++)
    {
        order[index] = (uint8_t)((index < PRESETS) ? PRESETS - 1 - index : index);
    }
    control_set_preset_order(order);
    show_preset(19, "FIRST");
    check((fake_system.label == 0) && (fake_system.bank == 0), "the number on the screen is the place in the list");
    control_request_preset_down();
    control_drain();
    check(fake_system.preset == FAKE_NO_PRESET, "stops at the first preset");
    control_request_preset_up();
    control_drain();
    check(fake_system.preset == 18, "goes on in the order of the list");
    control_request_preset_index(4);
    control_drain();
    check(fake_system.preset == 15, "a chosen place in the list is the right preset");
    control_request_preset_index(200);
    control_drain();
    check(fake_system.preset == 15, "a preset that doesn't exist is ignored");

    order[3] = order[4];
    control_set_preset_order(order);
    check(is_order_complete(), "an order with the same preset twice is refused");

    control_set_config_item_int(CONFIG_ITEM_LOOP_AROUND, 1);
    show_preset(0, "LAST");
    control_request_preset_up();
    control_drain();
    check(fake_system.preset == 19, "from the last to the first");
    show_preset(19, "FIRST");
    control_request_preset_down();
    control_drain();
    check(fake_system.preset == 0, "from the first to the last");
    show_preset(0, "LAST");
    control_request_ab_bank_down();
    control_drain();
    check(fake_system.ab_slots == ((18 << 8) | 19), "the A/B bank goes around too");
}

static void test_setlist(void)
{
    static const uint8_t Show[] = {5, 5, 9};

    start_fresh();
    show_preset(2, "NAME");
    setlist_replace(Show, sizeof(Show));
    control_request_setlist_start();
    control_drain();
    check(fake_system.preset == 5, "a setlist starts with its first preset");
    show_preset(5, "NAME");
    uint32_t requests = fake_system.preset_requests;
    control_request_preset_up();
    control_drain();
    check((fake_system.preset_requests == requests) && (setlist_get_position() == 1), "the same preset twice isn't selected again");
    control_request_preset_up();
    control_drain();
    check(fake_system.preset == 9, "then comes the next one");
    show_preset(9, "NAME");
    control_request_preset_up();
    control_drain();
    check(fake_system.preset == 9, "stops at the end of the show");
    check(fake_system.songs == 0, "songs without scene and tempo ask for nothing");

    tSetlistSong song = {.preset = 5, .scene = 2, .bpm = 96};
    setlist_set_song(1, &song);
    requests = fake_system.preset_requests;
    control_request_preset_down();
    control_drain();
    check((fake_system.preset_requests == requests + 1) && (fake_system.songs == 1) && (fake_system.song_preset == 5) && (fake_system.song_scene == 0)
        && (fake_system.song_bpm == 96), "the tempo of a song is used, but not an empty scene");
    show_preset(5, "NAME");
    tone_scenes_capture(5, 1);
    control_request_preset_down();
    control_request_preset_up();
    control_drain();
    check((fake_system.songs == 2) && (fake_system.song_scene == 2), "and its scene when there is one");

    song = (tSetlistSong){.preset = 5, .boost = SONG_BOOST_OFF};
    setlist_set_song(0, &song);
    control_request_preset_down();
    control_drain();
    check((fake_system.songs == 3) && (fake_system.song_scene == 0) && (fake_system.song_bpm == 0) && (fake_system.song_boost == SONG_BOOST_OFF),
        "a song can have only a boost");
}

static void test_notes(void)
{
    static const char Korean[] = "가나다라마바사아자차카타파하가나다라마바사아자차카타파하";
    char text[MAX_PRESET_USER_TEXT_LENGTH];

    start_fresh();
    show_preset(3, "NAME");
    control_set_user_text((char*)Korean);
    control_drain();
    restart_board();
    show_preset(3, "NAME");
    check((strlen(fake_system.description) == 63) && (strncmp(fake_system.description, Korean, 63) == 0), "a long Korean note keeps 21 whole letters after a restart");
    control_get_preset_user_text(4, text);
    check(text[0] == 0, "other presets have no note");

    fake_nvs_fails = true;
    control_set_user_text("no");
    control_drain();
    check(strcmp(fake_system.toast, "Not saved") == 0, "it is told when a note can't be saved");
    fake_nvs_fails = false;
}

static void test_language(void)
{
    start_fresh();
    tLanguage other = ui_language_is_english() ? LANGUAGE_KOREAN : LANGUAGE_ENGLISH;
    bool was_english = ui_language_is_english();

    control_request_language(ui_language_get());
    control_drain();
    check(fake_system.restarts == 0, "the same language again doesn't restart");
    control_request_language(other);
    control_drain();
    check(fake_system.restarts == 1, "another language restarts once");
    restart_board();
    check(ui_language_is_english() != was_english, "the language is kept");
    control_request_config_reset(CONFIG_RESET_ALL);
    control_drain();
    restart_board();
    check(ui_language_is_english() != was_english, "a reset of the settings keeps the language");
}

static void test_reset(void)
{
    char text[MAX_PRESET_USER_TEXT_LENGTH];

    for (uint32_t group = 1; group <= CONFIG_RESET_APPEARANCE; group <<= 1)
    {
        start_fresh();
        show_preset(3, "NAME");
        control_set_config_item_int(CONFIG_ITEM_MV_CHOC_ENABLE, 0);
        control_set_config_item_int(CONFIG_ITEM_MIDI_CHANNEL, 7);
        control_set_config_item_int(CONFIG_ITEM_EXT_FOOTSW_PRESET_LAYOUT, FOOTSWITCH_LAYOUT_2X3);
        control_set_config_item_string(CONFIG_ITEM_MDNS_NAME, "other");
        control_set_config_item_int(CONFIG_ITEM_LOOP_AROUND, 1);
        control_get_pc_map()[0] = 9;
        control_set_user_text("note");
        control_save_user_data(0);
        control_request_config_reset(group);
        control_drain();
        bool is_restarted = fake_system.restarts == 1;
        restart_board();
        control_get_preset_user_text(3, text);
        char name[MAX_MDNS_NAME];
        control_get_config_item_string(CONFIG_ITEM_MDNS_NAME, name);
        uint32_t reset = ((control_get_config_item_int(CONFIG_ITEM_MV_CHOC_ENABLE) == 1) ? CONFIG_RESET_BLUETOOTH : 0)
            | ((control_get_config_item_int(CONFIG_ITEM_MIDI_CHANNEL) == 1) ? CONFIG_RESET_MIDI : 0)
            | ((control_get_config_item_int(CONFIG_ITEM_EXT_FOOTSW_PRESET_LAYOUT) == FOOTSWITCH_LAYOUT_1X4) ? CONFIG_RESET_FOOTSWITCH : 0)
            | ((strcmp(name, "tonex") == 0) ? CONFIG_RESET_WIFI : 0) | ((control_get_pc_map()[0] == 0) ? CONFIG_RESET_PRESET_MAP : 0)
            | ((control_get_config_item_int(CONFIG_ITEM_LOOP_AROUND) == 0) ? CONFIG_RESET_GENERAL : 0) | ((text[0] == 0) ? CONFIG_RESET_APPEARANCE : 0);
        char title[80];
        snprintf(title, sizeof(title), "reset of group %u changes only that one", (unsigned)group);
        check(is_restarted && (reset == group), title);
    }
    start_fresh();
    control_request_config_reset(0);
    control_request_config_reset(0x100);
    control_drain();
    check(fake_system.restarts == 0, "a reset of unknown groups is ignored");
}

#include "storage_tests.c"

int main(void)
{
    test_settings();
    test_damaged_storage();
    test_damaged_general();
    test_storage();
    test_steps();
    test_setlist();
    test_notes();
    test_language();
    test_reset();
    test_web_backups();
    test_files();
    test_memory();
    start_fresh();
    test_inputs();
    printf("%s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
