// Tests firmware modules that need no display or pedal. Exit code 0 on success
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_err.h"
#include "message_reassembler.h"
#include "control.h"
#include "tonex_params.h"
#include "tone_snapshot.h"
#include "tone_scenes.h"
#include "solo_boost.h"
#include "tone_backup.h"
#include "usb_comms.h"

extern bool fake_nvs_fails;

#define MAX_LOG     256

int test_math(void);
int test_skins_and_stage(void);
int test_setlist(void);
int test_show(void);
int test_midi(void);
int test_utf8(void);
int test_hangul(void);
int test_sync(void);
int test_flows(void);
int test_small_modules(void);

static int failures;
static char message_log[MAX_LOG];
static tModellerParameter params[TONEX_GLOBAL_LAST];

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

esp_err_t tonex_params_get_locked_access(tModellerParameter** param_ptr)
{
    *param_ptr = params;
    return ESP_OK;
}

esp_err_t tonex_params_release_locked_access(void) { return ESP_OK; }

// shows the frame marker as ~, and separates the messages with a space
static void log_message(uint8_t* message, uint16_t length)
{
    size_t used = strlen(message_log);
    snprintf(&message_log[used], MAX_LOG - used, "%.*s ", (int)length, (char*)message);
}

static void check_feed(const char* const* parts, const char* expected, const char* name)
{
    uint8_t buffer[16];
    uint8_t data[64];
    tMessageReassembler reassembler;

    message_reassembler_init(&reassembler, buffer, sizeof(buffer));
    message_log[0] = 0;
    for (; *parts != NULL; parts++)
    {
        uint16_t length = (uint16_t)strlen(*parts);
        memcpy(data, *parts, length);
        message_reassembler_feed(&reassembler, data, length, log_message);
    }
    check(strcmp(message_log, expected) == 0, name);
    if (strcmp(message_log, expected) != 0)
    {
        printf("  got \"%s\", expected \"%s\"\n", message_log, expected);
    }
}

#define FEED(expected, name, ...) check_feed((const char* const[]){__VA_ARGS__, NULL}, expected, name)

static void test_reassembler(void)
{
    // ~ is 0x7E, the frame marker
    FEED("~ab~ ", "one message", "~ab~");
    FEED("~ab~ ~cd~ ", "two messages in one transfer", "~ab~~cd~");
    FEED("~abcd~ ", "message split in two", "~ab", "cd~");
    FEED("~abcd~ ", "message split in four", "~", "ab", "cd", "~");
    FEED("~ab~ ~cd~ ", "split in the second message", "~ab~~c", "d~");
    FEED("~ab~ ~cd~ ", "end of one and start of the next together", "~a", "b~~cd~");
    FEED("~cd~ ", "lost end: next message still arrives", "~ab", "~cd~");
    FEED("~cd~ ", "junk before a message", "xx~cd~");
    FEED("~cd~ ", "too long message is dropped", "~0123456789", "0123456789", "~cd~");
    FEED("", "empty transfer", "");
}

static uint32_t received;

static void count_message(uint8_t* message, uint16_t length)
{
    // touches all of it, so that a wrong length is found by the memory check
    for (uint16_t index = 0; index < length; index++)
    {
        received += message[index] == 0x7E;
    }
}

// a bad cable or an unknown firmware of the pedal. Finds most with "build.bat check"
static void test_damaged_data(void)
{
    static const char Start[] = {(char)0xBA, 0x03, (char)0xBA, 0x6D};
    uint8_t* partial = malloc(64);
    tMessageReassembler reassembler;
    uint32_t completed = 0;

    srand(1);
    message_reassembler_init(&reassembler, partial, 64);
    tone_backup_note_name(0, "A");
    for (int round = 0; round < 20000; round++)
    {
        uint16_t length = (uint16_t)(rand() % 700);
        uint8_t* data = malloc(length + 1);

        for (uint16_t index = 0; index < length; index++)
        {
            data[index] = (uint8_t)((rand() % 4 == 0) ? 0x7E : ((rand() % 3 == 0) ? 0x88 : rand()));
        }
        if (length > sizeof(Start))
        {
            memcpy(&data[rand() % (length - sizeof(Start))], Start, sizeof(Start));
        }
        tone_backup_start(0);
        completed += tone_backup_receive("A", data, length, 0) != TONE_BACKUP_WAIT;
        tone_backup_stop();
        message_reassembler_feed(&reassembler, data, length, count_message);
        free(data);
    }
    free(partial);
    check((completed == 0) && (received > 0), "damaged data is refused");
}

static int restore_all(uint16_t preset)
{
    uint16_t index;
    float value;
    int count = 0;

    if (!tone_snapshot_start_restore(preset))
    {
        return -1;
    }
    while (tone_snapshot_is_restoring() && tone_snapshot_get_next_change(&index, &value))
    {
        params[index].Value = value;
        count++;
    }
    return count;
}

static void test_snapshot(void)
{
    check(restore_all(3) == -1, "nothing to restore before a preset is loaded");

    params[0].Value = 1.0f;
    params[5].Value = 5.0f;
    tone_snapshot_preset_loaded(3);
    check(restore_all(3) == 0, "unchanged tone sends nothing");

    params[5].Value = 9.0f;
    params[TONEX_PARAM_LAST - 1].Value = 2.0f;
    tone_snapshot_preset_loaded(3);
    check(restore_all(3) == 2, "only changed parameters are sent");
    check(params[5].Value == 5.0f && params[TONEX_PARAM_LAST - 1].Value == 0.0f, "original values are back");
    check(!tone_snapshot_is_restoring(), "restore ends");

    check(restore_all(4) == -1, "another preset is never overwritten");
    params[5].Value = 7.0f;
    tone_snapshot_start_restore(3);
    tone_snapshot_preset_changing(4);
    check(!tone_snapshot_is_restoring(), "changing preset stops the restore");
    check(restore_all(3) == -1, "old tone is gone after changing preset");
}

static bool load_scene(uint16_t preset, uint8_t scene, uint16_t active_preset)
{
    uint16_t index;
    float value;

    if (!tone_snapshot_start_scene(preset, scene, active_preset))
    {
        return false;
    }
    while (tone_snapshot_get_next_change(&index, &value))
    {
        params[index].Value = value;
    }
    return true;
}

static void test_scenes(void)
{
    tone_scenes_load();
    tone_snapshot_reset();
    tone_snapshot_preset_loaded(3);
    check(!tone_scenes_is_saved(3, 0), "no scenes at first");
    check(!load_scene(3, 0, 3), "an empty scene can't be loaded");

    params[5].Value = 5.0f;
    tone_scenes_capture(3, 0);
    params[5].Value = 8.0f;
    tone_scenes_capture(3, 2);
    check(tone_scenes_is_active(3, 2) && !tone_scenes_is_active(3, 0), "the matching scene is active");
    check(load_scene(3, 0, 3) && (params[5].Value == 5.0f), "loading a scene");
    check(!load_scene(3, 2, 4) && (params[5].Value == 5.0f), "never loaded into another preset");
    check(!tone_scenes_capture(20, 0) && !tone_scenes_capture(0, TONE_SCENE_COUNT), "invalid numbers are refused");

    check(tone_scenes_save(3) == ESP_OK, "saving");
    tone_scenes_load();
    check(tone_scenes_is_saved(3, 0) && !tone_scenes_is_saved(3, 1) && tone_scenes_is_saved(3, 2), "scenes are there after a restart");
    check(load_scene(3, 2, 3) && (params[5].Value == 8.0f), "with the same values");

    tone_snapshot_preset_changing(4);
    tone_snapshot_preset_loaded(4);
    tone_snapshot_preset_changing(3);
    check(tone_snapshot_start_scene(3, 0, 3) && !tone_snapshot_is_restoring(), "a scene waits until its preset is read");
    tone_snapshot_preset_loaded(3);
    check(tone_snapshot_is_restoring() && tone_snapshot_is_scene(), "and is sent then");
    tone_snapshot_preset_changing(4);
    tone_snapshot_start_scene(3, 0, 3);
    tone_snapshot_preset_changing(4);
    tone_snapshot_preset_loaded(4);
    check(!tone_snapshot_is_restoring(), "but not into another preset");
}

void usb_modify_parameter(uint16_t index, float value)
{
    params[index].Value = value;
}

static void test_solo(void)
{
    float* volume = &params[TONEX_GLOBAL_MASTER_VOLUME].Value;

    params[TONEX_GLOBAL_MASTER_VOLUME].Max = 3.0f;
    params[TONEX_GLOBAL_MASTER_VOLUME].Min = -40;
    *volume = -10.0f;
    check(solo_boost_set(true) && (*volume == -7.0f), "solo is louder");
    check(solo_boost_set(true) && (*volume == -7.0f), "switching on twice changes nothing");
    check(solo_boost_set(false) && (*volume == -10.0f), "back to the old volume");
    solo_boost_set(true);
    *volume = -10.0f;
    solo_boost_set(false);
    check(*volume == -10.0f, "not quieter if the pedal was slow to confirm");
    solo_boost_set(true);
    *volume = -5.0f;
    solo_boost_set(false);
    check(*volume == -8.0f, "a change during the solo is kept");
    *volume = 1.0f;
    solo_boost_set(true);
    check(*volume == 3.0f, "stops at the maximum");
    solo_boost_set(false);
    check(*volume == 1.0f, "and still returns to the old volume");
    *volume = 3.0f;
    check(!solo_boost_set(true) && !solo_boost_is_on(), "no solo without room to get louder");
}

// as the pedal sends it: something, the marker, then 0x88 and a float for each parameter
static uint16_t make_reply(uint8_t* data, float value)
{
    static const uint8_t Start[] = {1, 2, 3, 0xBA, 0x03, 0xBA, 0x6D};
    uint16_t length = sizeof(Start);

    memcpy(data, Start, sizeof(Start));
    for (int index = 0; index < TONEX_PARAM_LAST; index++, length += 5)
    {
        float item = value + index;
        data[length] = 0x88;
        memcpy(&data[length + 1], &item, sizeof(item));
    }
    return length;
}

static tToneBackupStep reply(const char* name, float value, uint16_t missing)
{
    uint8_t data[1024];
    uint16_t length = make_reply(data, value);
    return tone_backup_receive(name, data, length - missing, 1000);
}

static void test_backup(void)
{
    static float values[TONEX_PARAM_LAST];
    char name[8];
    bool is_right = true;

    tone_backup_load();
    check(!tone_backup_is_saved() && !tone_snapshot_start_backup(3), "no backup at first");
    for (int preset = 0; preset < TONE_BACKUP_PRESETS; preset++)
    {
        snprintf(name, sizeof(name), "P%d", preset);
        tone_backup_note_name(preset, name);
    }

    tone_backup_start(1000);
    for (int preset = 0; preset < TONE_BACKUP_PRESETS; preset++)
    {
        is_right &= tone_backup_get_wanted() == preset;
        snprintf(name, sizeof(name), "P%d", preset);
        is_right &= reply(name, preset * 1000.0f, 0) == ((preset == TONE_BACKUP_PRESETS - 1) ? TONE_BACKUP_COMPLETE : TONE_BACKUP_NEXT);
    }
    check(is_right && !tone_backup_is_reading() && tone_backup_is_saved(), "all presets are read");
    check(tone_backup_save() == ESP_OK, "saving the backup");
    tone_backup_load();
    check(tone_backup_get(19, values) && (values[5] == 19005) && tone_backup_get(0, values) && (values[1] == 1), "backup is there after a restart");

    tone_backup_start(1000);
    reply("P0", 7, 0);
    check(reply("P5", 7, 0) == TONE_BACKUP_WAIT, "a reply of another preset stops it");
    check(tone_backup_is_reading() && !tone_backup_check_failed(1500), "late replies are ignored");
    check(tone_backup_check_failed(2500) && !tone_backup_is_reading(), "then it goes on");
    check(tone_backup_get(0, values) && (values[1] == 1), "the old backup is kept");
    tone_backup_start(1000);
    check(reply("P0", 7, 1) == TONE_BACKUP_WAIT, "a short reply is refused");
    tone_backup_stop();
    tone_backup_start(1000);
    check(!tone_backup_check_failed(3900) && !tone_backup_check_failed(4100) && tone_backup_check_failed(5200), "no reply at all");

    uint16_t index;
    float value;
    tone_snapshot_reset();
    check(!tone_snapshot_start_backup(3), "not before the preset is loaded");
    tone_snapshot_preset_loaded(3);
    check(tone_snapshot_start_backup(3), "restoring starts");
    while (tone_snapshot_get_next_change(&index, &value))
    {
        params[index].Value = value;
    }
    check((params[0].Value == 3000) && (params[TONEX_PARAM_LAST - 1].Value == 3000 + TONEX_PARAM_LAST - 1), "restored values");
    memset(params, 0, sizeof(params));
    tone_snapshot_reset();
}

static uint16_t make_details(uint8_t* data, float first_value)
{
    const uint8_t start[] = {0xBA, 0x03, 0xBA, 0x6D};

    memcpy(data, start, sizeof(start));
    for (int index = 0; index < TONEX_PARAM_LAST; index++)
    {
        float value = first_value + index;
        data[4 + index * 5] = 0x88;
        memcpy(&data[5 + index * 5], &value, sizeof(value));
    }
    return 4 + TONEX_PARAM_LAST * 5;
}

static bool read_origins(const char* name, float first_value, uint16_t active_at_end)
{
    static uint8_t data[4 + TONEX_PARAM_LAST * 5];
    uint16_t length = make_details(data, first_value);

    tone_origin_start(3);
    tone_origin_receive(3, name, data, length);
    tone_origin_receive(4, "", data, length);
    tone_origin_receive(5, "Short", data, length - 1);
    tone_origin_check_active(active_at_end);
    return tone_origin_finish();
}

static void test_origin(void)
{
    static float values[TONEX_PARAM_LAST];
    bool is_covered[TONEX_PARAM_LAST] = {false};
    bool is_right = true;
    uint16_t first;
    uint16_t end;
    uint16_t index;
    float value;

    for (int effect = 0; effect < TONE_EFFECT_ALL; effect++)
    {
        is_right &= tone_origin_get_range((tToneEffect)effect, &first, &end) && (first < end);
        for (index = first; index < end; index++)
        {
            is_right &= !is_covered[index];
            is_covered[index] = true;
        }
    }
    for (index = 0; index < TONEX_PARAM_LAST; index++)
    {
        is_right &= is_covered[index];
    }
    check(is_right && tone_origin_get_range(TONE_EFFECT_ALL, &first, &end) && (first == 0) && (end == TONEX_PARAM_LAST)
        && !tone_origin_get_range((tToneEffect)(TONE_EFFECT_ALL + 1), &first, &end), "each parameter is of one effect");

    tone_origin_load();
    check(!tone_origin_get(3, "Lead", values), "no original tone at first");
    check(!read_origins("Lead", 500, 7) && !tone_origin_get(3, "Lead", values), "nothing is kept if the preset changes meanwhile");
    check(read_origins("Lead", 100, 3) && tone_origin_get(3, "Lead", values) && (values[5] == 105), "the first tone is kept");
    check(!tone_origin_get(4, "", values) && !tone_origin_get(5, "Short", values), "no name or no values are refused");
    check(!read_origins("Lead", 200, 3) && tone_origin_get(3, "Lead", values) && (values[5] == 105), "changes don't replace it");
    fake_nvs_fails = true;
    check(tone_origin_save() != ESP_OK, "a failed save is reported");
    fake_nvs_fails = false;
    check(tone_origin_save() == ESP_OK, "saving it at the second try");
    tone_origin_load();
    check(tone_origin_get(3, "Lead", values) && (values[5] == 105), "it is there after a restart");
    check(!tone_origin_get(3, "Other", values), "but not for a preset of another name");

    tone_snapshot_reset();
    tone_backup_note_name(3, "Lead");
    check(!tone_snapshot_start_origin(3, TONE_EFFECT_EQ), "not before the preset is loaded");
    tone_snapshot_preset_loaded(3);
    check(tone_snapshot_start_origin(3, TONE_EFFECT_EQ), "reset of the EQ starts");
    while (tone_snapshot_get_next_change(&index, &value))
    {
        params[index].Value = value;
    }
    check((params[TONEX_PARAM_EQ_POST].Value == 100 + TONEX_PARAM_EQ_POST) && (params[TONEX_PARAM_EQ_TREBLE_FREQ].Value == 100 + TONEX_PARAM_EQ_TREBLE_FREQ),
        "the EQ has its first values");
    check((params[TONEX_PARAM_EQ_POST - 1].Value == 0) && (params[TONEX_PARAM_MODEL_AMP_ENABLE].Value == 0) && !tone_snapshot_is_restoring(),
        "the other effects stay");
    check(restore_all(3) == TONEX_PARAM_MODEL_AMP_ENABLE - TONEX_PARAM_EQ_POST, "undo still knows the whole tone");
    check(!tone_snapshot_start_origin(4, TONE_EFFECT_EQ), "another preset is never changed");
    params[5].Value = 77;
    check(!tone_snapshot_keep_origin(4) && tone_snapshot_keep_origin(3) && tone_origin_save() == ESP_OK, "the user saves the tone");
    tone_origin_load();
    check(tone_origin_get(3, "Lead", values) && (values[5] == 77), "it replaces the first one, also after a restart");

    check(read_origins("New", 300, 3) && tone_origin_get(3, "New", values) && (values[5] == 305), "a new preset replaces it");
    memset(params, 0, sizeof(params));
    tone_snapshot_reset();
}

int main(void)
{
    test_backup();
    test_origin();
    test_scenes();
    test_solo();
    test_reassembler();
    test_damaged_data();
    test_snapshot();
    failures += test_math();
    failures += test_skins_and_stage();
    failures += test_setlist();
    failures += test_show();
    failures += test_midi();
    failures += test_utf8();
    failures += test_hangul();
    failures += test_sync();
    failures += test_flows();
    failures += test_small_modules();
    printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
