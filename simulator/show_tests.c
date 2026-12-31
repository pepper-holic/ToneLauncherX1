// Songs and several setlists. Part of module_tests.exe
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "nvs.h"
#include "setlist.h"

static int failures;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static void test_songs(void)
{
    const tSetlistSong opener = {.preset = 3, .scene = 2, .bpm = 128, .title = "Opener"};
    const tSetlistSong bad[] = {{.preset = 200}, {.scene = 4}, {.bpm = 39}, {.bpm = 241}};
    tSetlistSong song;
    char name[SETLIST_TEXT_LENGTH];
    bool is_refused = true;

    setlist_clear();
    check(setlist_replace_list(1, "Saturday", &opener, 1) && (setlist_get_count() == 0) && (setlist_get_count_of(1) == 1), "a list that isn't in use can be filled");
    setlist_add(7);
    uint32_t version = setlist_get_version();
    check(setlist_set_song(0, &opener) && !setlist_set_song(1, &opener) && (setlist_get_version() != version), "a song gets its scene, tempo and title");
    for (size_t index = 0; index < sizeof(bad) / sizeof(bad[0]); index++)
    {
        is_refused &= !setlist_set_song(0, &bad[index]) && !setlist_replace_list(0, "", &bad[index], 1);
    }
    check(is_refused && setlist_get_song(0, &song) && (memcmp(&song, &opener, sizeof(song)) == 0), "wrong scenes and tempos are refused");
    setlist_add(9);
    setlist_swap_with_next(0);
    check(setlist_get_song(1, &song) && (song.bpm == 128) && (strcmp(song.title, "Opener") == 0), "they move with the song");

    uint8_t preset;
    setlist_start(9, &preset);
    check(setlist_peek_next_song(false, &song) && (song.scene == 2), "the next song is known");
    tSetlistSong songs[] = {{.preset = 9, .title = "Named"}, opener};
    setlist_replace_list(0, "Sunday", songs, 2);
    check(setlist_is_started() && (setlist_get_position() == 0), "other titles don't end the show");
    songs[1].preset = 4;
    setlist_replace_list(0, "", songs, 2);
    check(!setlist_is_started(), "but other presets do");
    songs[1].preset = 3;
    setlist_replace_list(0, "", songs, 2);
    setlist_start(9, &preset);
    setlist_select(0);
    check(setlist_is_started(), "choosing the same list doesn't stop it");
    setlist_select(1);
    check(!setlist_is_started() && (setlist_get_position() == -1) && (setlist_get(0) == 3), "choosing another one stops it");
    check(setlist_save() == ESP_OK, "saving all lists");
    setlist_replace_list(1, "", NULL, 0);
    setlist_load();
    setlist_get_name(1, name);
    check((setlist_get_selected() == 1) && (strcmp(name, "Saturday") == 0) && (setlist_get_count_of(0) == 2) && setlist_get_song(0, &song)
        && (song.bpm == 128), "all of it is there after a restart");
    setlist_select(SETLIST_COUNT);
    check((setlist_get_selected() == 1) && !setlist_replace_list(SETLIST_COUNT, "", NULL, 0), "there are only four lists");
    setlist_clear();
}

// up to version 0.2 there was one list, with only the presets
static void test_old_setlist(void)
{
    struct
    {
        uint8_t count;
        uint8_t presets[SETLIST_MAX];
    } old = {.count = 3, .presets = {5, 1, 5}};
    nvs_handle_t handle;

    nvs_open("storage", NVS_READWRITE, &handle);
    nvs_set_blob(handle, "setlist", &old, sizeof(old));
    nvs_open_from_partition("scenes", "setlists", NVS_READWRITE, &handle);
    nvs_erase_key(handle, "list0");
    setlist_load();
    check((setlist_get_count() == 3) && (setlist_get(0) == 5) && (setlist_get(1) == 1), "the setlist of an older version is taken over");
    setlist_remove(0);
    setlist_save();
    setlist_load();
    check(setlist_get_count() == 2, "but only once");
    setlist_clear();
    setlist_load();
    check(setlist_get_count() == 0, "and it doesn't come back");
}

int test_show(void)
{
    test_songs();
    test_old_setlist();
    return failures;
}
