#ifndef _HANGUL_INPUT_H
#define _HANGUL_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#define HANGUL_FIRST_KEY    0x3131      // the single letters, consonants and vowels
#define HANGUL_LAST_KEY     0x3163

bool hangul_is_key(uint32_t letter);

// Puts a key onto the letter before it, 0 for none. "result" replaces that letter. Returns how many letters it has, 1 or 2
int hangul_add(uint32_t before, uint32_t key, uint32_t result[2]);

// What is left of a letter without its last key, 0 if nothing
uint32_t hangul_remove(uint32_t letter);

#endif
