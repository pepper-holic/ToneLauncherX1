#pragma once

#include <stddef.h>
#include "setlist.h"

// popup for the title, scene, boost and tempo of a song in the setlist. Calls on_closed if something was changed
void display_song_open(uint8_t index, void (*on_changed)(void));

// scene, tempo and boost in one line, the boost last because a narrow list cuts the end. Empty if it has none
void display_song_describe(const tSetlistSong* song, char* text, size_t size);
