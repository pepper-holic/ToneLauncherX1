// Tones and setlists on their way through the web page, part of control_tests.exe
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_err.h"
#include "control.h"
#include "setlist.h"
#include "tone_backup.h"
#include "tone_scenes.h"
#include "tonex_params.h"
#include "web_setlists.h"
#include "web_tones.h"
#include "control_stubs.h"

#define MESSAGE_SIZE    (40 * 1024)         // as in wifi_config.c
#define DAMAGED_ROUNDS  2000

typedef bool (*tApply)(jparse_ctx_t* json);

static char message[MESSAGE_SIZE];

static bool apply(tApply function, const char* text)
{
    jparse_ctx_t json;
    bool is_good = false;

    if (json_parse_start(&json, text, (int)strlen(text)) == OS_SUCCESS)
    {
        is_good = function(&json);
        json_parse_end(&json);
    }
    return is_good;
}

static void build_tones(int preset)
{
    char request[40];
    json_gen_str_t json;
    jparse_ctx_t parsed;

    snprintf(request, sizeof(request), "{\"PRESET\":%d}", preset);
    json_parse_start(&parsed, request, (int)strlen(request));
    json_gen_str_start(&json, message, sizeof(message), NULL, NULL);
    web_tones_build_json(&json, &parsed);
    json_gen_str_end(&json);
    json_parse_end(&parsed);
}

static void fill_tone(float* values, float part)
{
    tModellerParameter* params;

    tonex_params_get_locked_access(&params);
    for (uint16_t index = 0; index < TONEX_PARAM_LAST; index++)
    {
        values[index] = params[index].Min + (params[index].Max - params[index].Min) * part;
    }
    tonex_params_release_locked_access();
}

static bool is_near(const float* values, const float* expected)
{
    for (uint16_t index = 0; index < TONEX_PARAM_LAST; index++)
    {
        float difference = values[index] - expected[index];

        if ((difference > 0.01f) || (difference < -0.01f))
        {
            return false;
        }
    }
    return true;
}

static void test_tones(void)
{
    static float tone[TONEX_PARAM_LAST];
    static float scenes[TONE_SCENE_COUNT][TONEX_PARAM_LAST];
    static float read[TONEX_PARAM_LAST];
    static char good[MESSAGE_SIZE];

    start_fresh();
    tone_backup_load();
    build_tones(4);
    check(strstr(message, "\"OK\":0") != NULL, "without a backup there are no tones to send");

    fill_tone(tone, 1.0f / 3);
    fill_tone(scenes[1], 1.0f);
    tone_backup_set(4, "Caf\xC3\xA9 \"X\"", tone);
    tone_backup_set(0, "", tone);
    tone_scenes_set(4, 1 << 1, scenes[0]);
    build_tones(4);
    strcpy(good, message);
    printf("tones of a preset: %d bytes\n", (int)strlen(good));

    fill_tone(read, 0.0f);
    tone_backup_set(4, "", read);
    tone_scenes_clear(4);
    check(apply(web_tones_apply, good), "the tones of a preset can be read again");
    control_request_save_tone_file();
    check(control_get_tone_file_state() == TONE_FILE_WAITING, "storing them takes a moment");
    control_drain();
    check(control_get_tone_file_state() == TONE_FILE_STORED, "then the web page can see that it worked");
    tone_backup_load();
    tone_scenes_load();
    char name[MAX_PRESET_NAME_LENGTH];
    check(tone_backup_get(4, read) && is_near(read, tone) && tone_backup_get_name(4, name) && (strcmp(name, "Caf\xC3\xA9 \"X\"") == 0),
        "the tone is there after a restart");
    check(tone_scenes_get(4, 1, read) && is_near(read, scenes[1]) && !tone_scenes_is_saved(4, 0) && !tone_scenes_is_saved(4, 2), "and its only scene");

    check(!apply(web_tones_apply, "{\"PRESET\":4,\"NAME\":\"a\",\"TONE\":[1,2],\"SCENES\":[[],[],[]]}")
        && !apply(web_tones_apply, "{\"PRESET\":20}") && tone_backup_get(4, read) && is_near(read, tone), "tones of another length are refused");

    size_t length = strlen(good);
    bool is_sane = true;
    srand(5);
    for (int round = 0; round < DAMAGED_ROUNDS; round++)
    {
        memcpy(message, good, length + 1);
        message[rand() % length] = "0123456789-,[]{}\":\\e."[rand() % 21];
        apply(web_tones_apply, message);
    }
    tModellerParameter* params;
    tone_backup_get(4, read);
    tonex_params_get_locked_access(&params);
    for (uint16_t index = 0; index < TONEX_PARAM_LAST; index++)
    {
        is_sane &= (read[index] >= params[index].Min) && (read[index] <= params[index].Max);
    }
    tonex_params_release_locked_access();
    check(is_sane && (fake_system.lock_errors == 0), "damaged files leave only values that the pedal knows");
}

static void test_lists(void)
{
    static tSetlistSong songs[SETLIST_MAX];
    json_gen_str_t json;
    tSetlistSong song;

    start_fresh();
    for (int index = 0; index < SETLIST_MAX; index++)
    {
        songs[index] = (tSetlistSong){.preset = 19, .scene = 3, .bpm = 240, .boost = SONG_BOOST_ON};
        memset(songs[index].title, '"', SETLIST_TEXT_LENGTH - 1);
    }
    for (uint8_t list = 0; list < SETLIST_COUNT; list++)
    {
        setlist_replace_list(list, songs[0].title, songs, SETLIST_MAX);
    }
    json_gen_str_start(&json, message, sizeof(message), NULL, NULL);
    web_setlists_build_json(&json);
    json_gen_str_end(&json);
    printf("full setlists: %d bytes\n", (int)strlen(message));
    check((strlen(message) < sizeof(message) - 1) && (message[strlen(message) - 1] == '}'), "the longest setlists fit into a message");

    // the page sends one of them back
    char* first_list = strstr(message, "{\"NAME\"");
    char* second_list = strstr(first_list + 1, "{\"NAME\"");
    static char full[MESSAGE_SIZE];
    snprintf(full, sizeof(full), "{\"LIST\":1,%.*s", (int)(second_list - first_list) - 2, first_list + 1);
    setlist_replace_list(1, "", NULL, 0);
    check(apply(web_setlists_apply, full) && (setlist_get_count_of(1) == SETLIST_MAX) && setlist_get_song_of(1, SETLIST_MAX - 1, &song)
        && (memcmp(&song, &songs[SETLIST_MAX - 1], sizeof(song)) == 0), "a full setlist of the page");

    check(apply(web_setlists_apply, "{\"LIST\":2,\"NAME\":\"Show\",\"SONGS\":[{\"PRESET\":4,\"SCENE\":1,\"BPM\":120,\"TITLE\":\"One\"}]}")
        && (setlist_get_count_of(2) == 1) && setlist_get_song_of(2, 0, &song) && (song.bpm == 120) && (strcmp(song.title, "One") == 0), "a setlist of the page");
    check((song.boost == SONG_BOOST_KEEP)
        && apply(web_setlists_apply, "{\"LIST\":2,\"NAME\":\"Show\",\"SONGS\":[{\"PRESET\":4,\"SCENE\":1,\"BPM\":120,\"BOOST\":2,\"TITLE\":\"One\"}]}")
        && setlist_get_song_of(2, 0, &song) && (song.boost == SONG_BOOST_ON), "with or without a boost");
    check(!apply(web_setlists_apply, "{\"LIST\":2,\"NAME\":\"\",\"SONGS\":[{\"PRESET\":1,\"SCENE\":1,\"BPM\":120,\"BOOST\":3,\"TITLE\":\"\"}]}")
        && setlist_get_song_of(2, 0, &song) && (song.boost == SONG_BOOST_ON), "but not with a wrong one");
    check(!apply(web_setlists_apply, "{\"LIST\":2,\"NAME\":\"\",\"SONGS\":[{\"PRESET\":20,\"SCENE\":1,\"BPM\":120,\"TITLE\":\"\"}]}")
        && !apply(web_setlists_apply, "{\"LIST\":2,\"NAME\":\"\",\"SONGS\":[{\"PRESET\":1,\"SCENE\":1,\"BPM\":30,\"TITLE\":\"\"}]}")
        && !apply(web_setlists_apply, "{\"LIST\":4,\"NAME\":\"\",\"SONGS\":[]}") && !apply(web_setlists_apply, "{\"LIST\":2,\"NAME\":\"\"}")
        && (setlist_get_count_of(2) == 1), "a wrong one changes nothing");
}

void test_files(void)
{
    test_tones();
    test_lists();
}
