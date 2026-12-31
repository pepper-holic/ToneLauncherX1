#pragma once

#include <stddef.h>
#include "setlist.h"

// popup for the scene and the tempo of a song in the setlist. Calls on_closed if something was changed
void display_song_open(uint8_t index, void (*on_changed)(void));

// scene and tempo in one line. Empty if it has none
void display_song_describe(const tSetlistSong* song, char* text, size_t size);
