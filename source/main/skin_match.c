#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "control.h"
#include "skin_match.h"
#include "skin_names.h"

#define WORDS_LENGTH    (2 * MAX_PRESET_NAME_LENGTH + 3)

#define NAME_PREFIX     " par "         // "(PAR)", a parametric model
#define NAME_SUFFIX     " amp "         // "(Amp)", without the cabinet

#define HASH_START      2166136261u     // FNV-1a
#define HASH_FACTOR     16777619u

static bool is_letter_or_digit(char letter)
{
    unsigned char code = (unsigned char)letter;

    return (code < 0x80) && isalnum(code);
}

// "MESA/Boogie® Mark IV" becomes " mesa boogie mark iv ", and "JCM800" the same as "JCM 800"
static void get_words(const char* name, char* words)
{
    size_t length = 0;

    words[length++] = ' ';
    for (; (*name != 0) && (length < WORDS_LENGTH - 3); name++)
    {
        if (is_letter_or_digit(*name))
        {
            char last = words[length - 1];
            if ((last != ' ') && (!isdigit((unsigned char)last) != !isdigit((unsigned char)*name)))
            {
                words[length++] = ' ';
            }
            words[length++] = (char)tolower((unsigned char)*name);
        }
        else if (words[length - 1] != ' ')
        {
            words[length++] = ' ';
        }
    }
    if (words[length - 1] != ' ')
    {
        words[length++] = ' ';
    }
    words[length] = 0;
}

static uint32_t get_hash(const char* words)
{
    size_t length = strlen(words);
    size_t suffix = strlen(NAME_SUFFIX);
    uint32_t hash = HASH_START;

    if (strncmp(words, NAME_PREFIX, strlen(NAME_PREFIX)) == 0)
    {
        words += strlen(NAME_PREFIX) - 1;
        length -= strlen(NAME_PREFIX) - 1;
    }
    if ((length > suffix) && (strcmp(&words[length - suffix], NAME_SUFFIX) == 0))
    {
        length -= suffix - 1;
    }
    for (size_t index = 0; index < length; index++)
    {
        hash = (hash ^ (uint8_t)words[index]) * HASH_FACTOR;
    }
    return hash;
}

static const tSkinName* find_name(uint32_t hash)
{
    uint32_t start = 0;
    uint32_t end = SkinNameCount;

    while (start < end)
    {
        uint32_t middle = (start + end) / 2;
        if (SkinNames[middle].hash == hash)
        {
            return &SkinNames[middle];
        }
        if (SkinNames[middle].hash < hash)
        {
            start = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    return NULL;
}

uint8_t skin_match_name(const char* name)
{
    char words[WORDS_LENGTH];

    get_words(name, words);
    const tSkinName* known = find_name(get_hash(words));
    if (known != NULL)
    {
        return known->skin;
    }
    for (uint32_t index = 0; index < SkinWordsCount; index++)
    {
        if (strstr(words, SkinWords[index].words) != NULL)
        {
            return SkinWords[index].skin;
        }
    }
    return AMP_SKIN_TONEXAMPBLACK;
}
