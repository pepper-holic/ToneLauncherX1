// The backup of the web page: read, restored, and damaged
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nvs.h"
#include "control.h"
#include "crash_record.h"
#include "event_log.h"
#include "preset_favorites.h"
#include "setlist.h"
#include "web_extras.h"
#include "control_stubs.h"

#define PRESETS         20
#define DAMAGED_ROUNDS  3000

static bool apply_json(const char* text)
{
    jparse_ctx_t json;
    bool is_complete = false;

    if (json_parse_start(&json, text, (int)strlen(text)) == OS_SUCCESS)
    {
        is_complete = web_extras_apply(&json);
        json_parse_end(&json);
    }
    return is_complete;
}

static void test_web_backup(void)
{
    static char backup[20 * 1024];
    static char again[sizeof(backup)];
    static const uint8_t Show[] = {7, 7, 1};
    json_gen_str_t json;
    char note[MAX_PRESET_USER_TEXT_LENGTH];

    start_fresh();
    for (uint8_t preset = 0; preset < PRESETS; preset++)
    {
        // the longest text for the page: each of these letters needs two
        memset(note, (preset % 2) ? '"' : '\\', sizeof(note));
        note[sizeof(note) - 1] = 0;
        control_set_preset_user_text(preset, note);
        control_set_preset_skin(preset, preset % SKIN_MAX);
        preset_favorites_set(preset, preset % 3 == 0);
    }
    control_drain();
    control_get_pc_map()[5] = 12;
    setlist_replace(Show, sizeof(Show));
    json_gen_str_start(&json, backup, sizeof(backup), NULL, NULL);
    web_extras_build_json(&json);
    json_gen_str_end(&json);
    check((strlen(backup) > 1000) && (strlen(backup) < sizeof(backup) - 1) && (backup[strlen(backup) - 1] == '}'), "a backup with the longest notes fits");

    start_fresh();
    // as the page does it: the settings before are still on their way
    control_save_user_data(0);
    check(apply_json(backup), "the backup can be read again");
    control_drain();
    check(fake_system.lost_messages == 0, "nothing gets lost while a backup is restored");
    restart_board();
    json_gen_str_start(&json, again, sizeof(again), NULL, NULL);
    web_extras_build_json(&json);
    json_gen_str_end(&json);
    check(strcmp(backup, again) == 0, "a restored backup is still complete after a restart");
}

static void test_damaged_backup(void)
{
    static char good[20 * 1024];
    static char bad[sizeof(good)];
    json_gen_str_t json;
    bool is_sane = true;

    start_fresh();
    json_gen_str_start(&json, good, sizeof(good), NULL, NULL);
    web_extras_build_json(&json);
    json_gen_str_end(&json);
    size_t length = strlen(good);
    srand(9);
    for (int round = 0; round < DAMAGED_ROUNDS; round++)
    {
        memcpy(bad, good, length + 1);
        for (int count = 1 + rand() % 4; count > 0; count--)
        {
            bad[rand() % length] = "0123456789-,[]{}\":\\x"[rand() % 20];
        }
        if (rand() % 4 == 0)
        {
            bad[rand() % length] = 0;
        }
        apply_json(bad);
        control_drain();
        for (uint8_t preset = 0; preset < PRESETS; preset++)
        {
            is_sane &= control_get_preset_skin(preset) < SKIN_MAX;
        }
        for (uint8_t index = 0; index < setlist_get_count(); index++)
        {
            is_sane &= setlist_get(index) < PRESETS;
        }
    }
    check(is_sane && (fake_system.lock_errors == 0), "damaged backups leave only presets and pictures that exist");
}

// wifi_config.c has 20 KB for a message
static void test_full_log(void)
{
    static char message[20 * 1024];
    json_gen_str_t json;

    for (int index = 0; index < 5000; index++)
    {
        event_log_load();
    }
    for (int index = 0; index < EVENT_LOG_SIZE; index++)
    {
        event_log_add_detail(LOG_BLUETOOTH_FAILED, (uint8_t)(100 + index % 2), UINT16_MAX);
    }
    memset(crash_caught.reason, 'x', sizeof(crash_caught.reason) - 1);
    memset(crash_caught.addresses, 0xFF, sizeof(crash_caught.addresses));
    crash_record_close();
    crash_record_load("0.1.13 123456789");
    json_gen_str_start(&json, message, sizeof(message), NULL, NULL);
    web_extras_build_events_json(&json);
    json_gen_str_end(&json);
    printf("full log: %d bytes\n", (int)strlen(message));
    check((strlen(message) < sizeof(message) - 4096) && (strstr(message, "\"CRASH\"") != NULL) && (strstr(message, "\"MEMORY\"") != NULL)
        && (message[strlen(message) - 1] == '}'), "the full log with a crash fits in a message");
}

void test_web_backups(void)
{
    test_full_log();
    test_web_backup();
    test_damaged_backup();
}
