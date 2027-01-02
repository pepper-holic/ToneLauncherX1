#ifndef _SETLIST_H
#define _SETLIST_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// The songs of a show in the order they are played, the same preset can be in it several times.
// There are several lists, and one of them is in use. While it is started, next and previous go through it. Thread safe
#define SETLIST_COUNT           4
#define SETLIST_MAX             60          // songs in each. A song can take several, one for each part of it
#define SETLIST_TEXT_LENGTH     43          // 14 Korean letters, with the 0 at the end
#define SETLIST_SCENES          3
#define SETLIST_BPM_MIN         40
#define SETLIST_BPM_MAX         240

typedef enum
{
    SONG_BOOST_KEEP,                        // leaves it. Another preset comes with its own
    SONG_BOOST_OFF,
    SONG_BOOST_ON,
    SONG_BOOST_LAST
} tSongBoost;

typedef struct
{
    uint8_t preset;
    uint8_t scene;                          // from 1, 0 leaves the tone of the preset
    uint8_t bpm;                            // 0 leaves the tempo
    uint8_t boost;                          // tSongBoost
    char title[SETLIST_TEXT_LENGTH];
} tSetlistSong;

// after tone_scenes_load(), as it is stored in the same partition
void setlist_load(void);

// writes to flash. Call control_request_save_setlist() instead, from other tasks
esp_err_t setlist_save(void);
esp_err_t setlist_clear(void);              // all lists

// only for setlist_storage.c
void setlist_init(void);                    // all lists are empty
bool setlist_take_unsaved(uint8_t list);
void setlist_keep_unsaved(uint8_t list);

// which one is in use. Choosing another one stops it
uint8_t setlist_get_selected(void);
void setlist_select(uint8_t list);
void setlist_get_name(uint8_t list, char* name);                    // SETLIST_TEXT_LENGTH, can be empty
uint8_t setlist_get_count_of(uint8_t list);
bool setlist_get_song_of(uint8_t list, uint8_t index, tSetlistSong* song);
// stops the one in use, except if its presets stay the same
bool setlist_replace_list(uint8_t list, const char* name, const tSetlistSong* songs, uint8_t count);

// the rest is about the one in use
uint8_t setlist_get_count(void);
uint8_t setlist_get(uint8_t index);
bool setlist_get_song(uint8_t index, tSetlistSong* song);
bool setlist_set_song(uint8_t index, const tSetlistSong* song);
bool setlist_add(uint8_t preset);               // false if it is full
void setlist_remove(uint8_t index);
void setlist_swap_with_next(uint8_t index);
bool setlist_replace(const uint8_t* presets, uint8_t count);
uint32_t setlist_get_version(void);             // another number after each change

// goes on at the current preset if it is in the list. Otherwise at the first one: "preset" has to be selected then.
// false if the list is empty
bool setlist_start(uint8_t current_preset, uint8_t* preset);
void setlist_stop(void);
bool setlist_is_started(void);
int setlist_get_position(void);                 // -1 if the first one comes next

// false at the end of the list
bool setlist_step(bool is_forward, bool is_loop, uint8_t* preset);
bool setlist_peek_next(bool is_loop, uint8_t* preset);
bool setlist_peek_next_song(bool is_loop, tSetlistSong* song);

#endif
