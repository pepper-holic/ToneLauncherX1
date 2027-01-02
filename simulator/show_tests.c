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
    const tSetlistSong opener = {.preset = 3, .scene = 2, .bpm = 128, .boost = SONG_BOOST_ON, .title = "Opener"};
    const tSetlistSong bad[] = {{.preset = 200}, {.scene = 4}, {.bpm = 39}, {.bpm = 241}, {.boost = SONG_BOOST_LAST}};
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
        && (song.bpm == 128) && (song.boost == SONG_BOOST_ON), "all of it is there after a restart");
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
        uint8_t presets[30];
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

// as version 0.2.1 has stored it: 30 songs, and none of them with a boost
static void test_first_setlists(void)
{
    static struct
    {
        uint8_t version;
        uint8_t count;
        char name[43];
        struct
        {
            uint8_t preset;
            uint8_t scene;
            uint8_t bpm;
            char title[43];
        } songs[30];
    } old = {.version = 1, .count = 30, .name = "Friday"};
    char name[SETLIST_TEXT_LENGTH];
    tSetlistSong song;
    nvs_handle_t handle;
    bool is_same = true;

    for (uint8_t index = 0; index < 30; index++)
    {
        old.songs[index].preset = index % 20;
        old.songs[index].scene = index % 4;
        old.songs[index].bpm = 100 + index;
        snprintf(old.songs[index].title, sizeof(old.songs[index].title), "Song %d", index);
    }
    nvs_open_from_partition("scenes", "setlists", NVS_READWRITE, &handle);
    nvs_set_blob(handle, "list2", &old, sizeof(old));
    for (int round = 0; round < 2; round++)
    {
        setlist_load();
        setlist_get_name(2, name);
        is_same &= (setlist_get_count_of(2) == 30) && (strcmp(name, "Friday") == 0);
        for (uint8_t index = 0; index < 30; index++)
        {
            is_same &= setlist_get_song_of(2, index, &song) && (song.preset == index % 20) && (song.scene == index % 4) && (song.bpm == 100 + index)
                && (song.boost == SONG_BOOST_KEEP) && (strcmp(song.title, old.songs[index].title) == 0);
        }
        setlist_select(2);
        setlist_add(1);
        setlist_remove(30);
        setlist_save();
    }
    check(is_same, "the setlists of version 0.2.1 stay, also after saving them again");

    old.count = 200;
    nvs_set_blob(handle, "list2", &old, sizeof(old));
    setlist_load();
    check(setlist_get_count_of(2) == 0, "a damaged one is left out");
    setlist_clear();
}

int test_show(void)
{
    test_songs();
    test_old_setlist();
    test_first_setlists();
    return failures;
}
