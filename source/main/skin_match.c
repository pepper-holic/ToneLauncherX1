#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "control.h"
#include "skin_match.h"
#include "skin_merge.h"
#include "skin_names.h"
#include "skin_tonenet.inc"

#define WORDS_LENGTH    (2 * MAX_PRESET_NAME_LENGTH + 3)

#define SIMILAR_LENGTH  5               // shorter words are too easy to mix up

#define NAME_PREFIX     " par "         // "(PAR)", a parametric model
#define NAME_SUFFIX     " amp "         // "(Amp)", without the cabinet

#define HASH_START      2166136261u     // FNV-1a
#define HASH_FACTOR     16777619u

static bool is_letter_or_digit(char letter)
{
    unsigned char code = (unsigned char)letter;

    return (code < 0x80) && isalnum(code);
}

static bool is_other_kind(char last, char next)
{
    return !isdigit((unsigned char)last) != !isdigit((unsigned char)next);
}

// "MESA/Boogie® Mark IV" becomes " mesa boogie mark iv ", and "JCM800" the same as "JCM 800".
// With has_capitals "RectiClean" becomes " recti clean " too
static void get_words(const char* name, bool has_capitals, char* words)
{
    size_t length = 0;
    bool is_after_small = false;

    words[length++] = ' ';
    for (; (*name != 0) && (length < WORDS_LENGTH - 3); name++)
    {
        if (is_letter_or_digit(*name))
        {
            char last = words[length - 1];
            bool is_new_word = has_capitals && is_after_small && isupper((unsigned char)*name);
            if ((last != ' ') && (is_other_kind(last, *name) || is_new_word))
            {
                words[length++] = ' ';
            }
            words[length++] = (char)tolower((unsigned char)*name);
            is_after_small = islower((unsigned char)*name);
        }
        else
        {
            if (words[length - 1] != ' ')
            {
                words[length++] = ' ';
            }
            is_after_small = false;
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

static const tSkinWords* find_words(const char* words)
{
    for (uint32_t index = 0; index < SkinWordsCount; index++)
    {
        if (strstr(words, SkinWords[index].words) != NULL)
        {
            return &SkinWords[index];
        }
    }
    return NULL;
}

// one letter is wrong, missing or too much, or two are swapped. The first one must be right
static bool is_similar(const char* word, size_t length, const char* brand)
{
    size_t brand_length = strlen(brand);
    size_t same = 0;

    if ((word[0] != brand[0]) || (length + 1 < brand_length) || (length > brand_length + 1))
    {
        return false;
    }
    while ((same < length) && (same < brand_length) && (word[same] == brand[same]))
    {
        same++;
    }

    const char* rest = &word[same];
    const char* brand_rest = &brand[same];
    size_t left = length - same;
    size_t brand_left = brand_length - same;

    if (left < brand_left)
    {
        return memcmp(rest, brand_rest + 1, left) == 0;
    }
    if (left > brand_left)
    {
        return memcmp(rest + 1, brand_rest, brand_left) == 0;
    }
    if ((left == 0) || (memcmp(rest + 1, brand_rest + 1, left - 1) == 0))
    {
        return true;
    }
    return (rest[0] == brand_rest[1]) && (rest[1] == brand_rest[0]) && (memcmp(rest + 2, brand_rest + 2, left - 2) == 0);
}

// a pedal that isn't known. "Drive" together with "cab" is a channel of an amp
static bool is_any_pedal(const char* words)
{
    static const char* const pedal_words[] = {" pedal ", " stomp ", " stompbox ", " overdrive ", " od ", " drive ", " distortion ", " booster ",
        " clean boost ", " compressor ", " equalizer "};

    if ((strstr(words, " cab ") != NULL) || (strstr(words, " amp ") != NULL))
    {
        return false;
    }
    for (size_t index = 0; index < sizeof(pedal_words) / sizeof(pedal_words[0]); index++)
    {
        if (strstr(words, pedal_words[index]) != NULL)
        {
            return true;
        }
    }
    return false;
}

static const tSkinWords* find_similar(const char* words)
{
    const char* word = words;

    while (*(word += strspn(word, " ")) != 0)
    {
        size_t length = strcspn(word, " ");
        for (uint32_t index = 0; (length >= SIMILAR_LENGTH) && (index < SkinBrandsCount); index++)
        {
            if (is_similar(word, length, SkinBrands[index].words))
            {
                return &SkinBrands[index];
            }
        }
        word += length;
    }
    return NULL;
}

// Ignore spacing and punctuation in ToneNET titles only. The generator
// supplies UTF-8 case pairs and symbols so other scripts stay intact.
static uint32_t normalized_hash(const char* name)
{
    uint32_t hash = HASH_START;
    while (*name)
    {
        uint8_t c = (uint8_t)*name;
        if (c < 0x80)
        {
            name++;
            if (is_letter_or_digit(c))
                hash = (hash ^ (uint8_t)tolower(c)) * HASH_FACTOR;
            continue;
        }

        size_t i = 0;
        for (; i < sizeof(ToneReplacements) / sizeof(ToneReplacements[0]); i++)
        {
            const char* from = ToneReplacements[i].from;
            size_t length = strlen(from);
            if (strncmp(name, from, length) == 0)
            {
                name += length;
                for (const char* to = ToneReplacements[i].to; *to; to++)
                    hash = (hash ^ (uint8_t)*to) * HASH_FACTOR;
                break;
            }
        }
        if (i == sizeof(ToneReplacements) / sizeof(ToneReplacements[0]))
        {
            hash = (hash ^ c) * HASH_FACTOR;
            name++;
        }
    }
    return hash;
}

static uint8_t lookup_tone(uint32_t hash, const uint32_t* hashes, const uint8_t* ids, size_t high)
{
    size_t low = 0;
    while (low < high)
    {
        size_t mid = low + (high - low) / 2;
        if (hashes[mid] == hash)
            return ids[mid];
        if (hashes[mid] < hash)
            low = mid + 1;
        else
            high = mid;
    }
    return 0;
}

static uint8_t match_tonenet(const char* name, uint8_t fallback, bool weak_pedal)
{
    if (!weak_pedal && !ToneCorrectable[fallback])
        return fallback;

    uint32_t raw = HASH_START;
    for (size_t i = 0; name[i] != 0; i++)
    {
        if (i >= MAX_PRESET_NAME_LENGTH - 1)
            return fallback;
        raw = (raw ^ (uint8_t)name[i]) * HASH_FACTOR;
    }
    // Different pictures can share a normalized title. Keep those exact.
    uint8_t id = lookup_tone(raw, ExactToneHashes, ExactToneIds, sizeof(ExactToneIds));
    if (!id)
        id = lookup_tone(normalized_hash(name), ToneHashes, ToneIds, sizeof(ToneIds));
    return id ? ToneFamilies[id] : fallback;
}

uint8_t skin_match_name(const char* name)
{
    char words[WORDS_LENGTH];

    get_words(name, false, words);
    const tSkinName* known = find_name(get_hash(words));
    if (known != NULL)
    {
        return skin_get_merged(known->skin);
    }
    const tSkinWords* found = find_words(words);
    if (found == NULL)
    {
        found = find_similar(words);
    }
    if (found == NULL)
    {
        get_words(name, true, words);
        found = find_words(words);
    }
    uint8_t fallback = found != NULL ? found->skin : (is_any_pedal(words) ? PEDAL_SKIN_TONEXPEDAL : AMP_SKIN_TONEXAMPBLACK);
    // A bare 808 can describe a boost in front of an amp. Keep explicit TS/OD models.
    bool weak_pedal = fallback == PEDAL_SKIN_IBANEZGREEN && found != NULL && strcmp(found->words, " 808 ") == 0;
    return skin_get_merged(match_tonenet(name, fallback, weak_pedal));
}
