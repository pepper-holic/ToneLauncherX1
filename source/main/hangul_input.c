#include "hangul_input.h"

#define FIRST_VOWEL     0x314F
#define FIRST_SYLLABLE  0xAC00
#define LAST_SYLLABLE   0xD7A3
#define VOWELS          21
#define ENDS            28          // with none
#define LENGTH(list)    ((int)(sizeof(list) / sizeof((list)[0])))

// the letters of a syllable, 0 for none
typedef struct
{
    uint32_t start;
    uint32_t vowel;
    uint32_t end;
} tSyllable;

typedef struct
{
    uint16_t first;
    uint16_t second;
    uint16_t whole;
} tPair;

// in the order of Unicode
static const uint16_t Starts[] = {L'ㄱ', L'ㄲ', L'ㄴ', L'ㄷ', L'ㄸ', L'ㄹ', L'ㅁ', L'ㅂ', L'ㅃ', L'ㅅ', L'ㅆ', L'ㅇ', L'ㅈ', L'ㅉ', L'ㅊ', L'ㅋ', L'ㅌ', L'ㅍ', L'ㅎ'};
static const uint16_t Ends[ENDS] = {0, L'ㄱ', L'ㄲ', L'ㄳ', L'ㄴ', L'ㄵ', L'ㄶ', L'ㄷ', L'ㄹ', L'ㄺ', L'ㄻ', L'ㄼ', L'ㄽ', L'ㄾ', L'ㄿ', L'ㅀ', L'ㅁ', L'ㅂ', L'ㅄ', L'ㅅ',
    L'ㅆ', L'ㅇ', L'ㅈ', L'ㅊ', L'ㅋ', L'ㅌ', L'ㅍ', L'ㅎ'};
static const tPair Pairs[] =
{
    {L'ㄱ', L'ㅅ', L'ㄳ'}, {L'ㄴ', L'ㅈ', L'ㄵ'}, {L'ㄴ', L'ㅎ', L'ㄶ'}, {L'ㄹ', L'ㄱ', L'ㄺ'}, {L'ㄹ', L'ㅁ', L'ㄻ'}, {L'ㄹ', L'ㅂ', L'ㄼ'},
    {L'ㄹ', L'ㅅ', L'ㄽ'}, {L'ㄹ', L'ㅌ', L'ㄾ'}, {L'ㄹ', L'ㅍ', L'ㄿ'}, {L'ㄹ', L'ㅎ', L'ㅀ'}, {L'ㅂ', L'ㅅ', L'ㅄ'},
    {L'ㅗ', L'ㅏ', L'ㅘ'}, {L'ㅗ', L'ㅐ', L'ㅙ'}, {L'ㅗ', L'ㅣ', L'ㅚ'}, {L'ㅜ', L'ㅓ', L'ㅝ'}, {L'ㅜ', L'ㅔ', L'ㅞ'}, {L'ㅜ', L'ㅣ', L'ㅟ'}, {L'ㅡ', L'ㅣ', L'ㅢ'}
};

bool hangul_is_key(uint32_t letter)
{
    return (letter >= HANGUL_FIRST_KEY) && (letter <= HANGUL_LAST_KEY);
}

static bool is_vowel(uint32_t key)
{
    return key >= FIRST_VOWEL;
}

static int find(const uint16_t* list, int length, uint32_t letter)
{
    for (int index = 0; index < length; index++)
    {
        if (list[index] == letter)
        {
            return index;
        }
    }
    return -1;
}

// 0 if they don't belong together
static uint32_t join(uint32_t first, uint32_t second)
{
    for (int index = 0; index < LENGTH(Pairs); index++)
    {
        if ((Pairs[index].first == first) && (Pairs[index].second == second))
        {
            return Pairs[index].whole;
        }
    }
    return 0;
}

// a single letter has no first part, and is its own second
static tPair split(uint32_t letter)
{
    for (int index = 0; index < LENGTH(Pairs); index++)
    {
        if (Pairs[index].whole == letter)
        {
            return Pairs[index];
        }
    }
    return (tPair){0, (uint16_t)letter, (uint16_t)letter};
}

static tSyllable take_apart(uint32_t letter)
{
    if (hangul_is_key(letter))
    {
        return is_vowel(letter) ? (tSyllable){0, letter, 0} : (tSyllable){letter, 0, 0};
    }
    if ((letter < FIRST_SYLLABLE) || (letter > LAST_SYLLABLE))
    {
        return (tSyllable){0, 0, 0};
    }

    uint32_t number = letter - FIRST_SYLLABLE;
    return (tSyllable){Starts[number / (VOWELS * ENDS)], FIRST_VOWEL + number / ENDS % VOWELS, Ends[number % ENDS]};
}

static uint32_t put_together(tSyllable syllable)
{
    if ((syllable.start == 0) || (syllable.vowel == 0))
    {
        return syllable.start + syllable.vowel;
    }

    uint32_t start = (uint32_t)find(Starts, LENGTH(Starts), syllable.start);
    return FIRST_SYLLABLE + (start * VOWELS + syllable.vowel - FIRST_VOWEL) * ENDS + (uint32_t)find(Ends, ENDS, syllable.end);
}

int hangul_add(uint32_t before, uint32_t key, uint32_t result[2])
{
    tSyllable syllable = take_apart(before);
    bool has_both = (syllable.start != 0) && (syllable.vowel != 0);

    if (is_vowel(key) && (syllable.end != 0))
    {
        // the end was the start of the next syllable
        tPair end = split(syllable.end);

        syllable.end = end.first;
        result[0] = put_together(syllable);
        result[1] = put_together((tSyllable){end.second, key, 0});
        return 2;
    }

    if (is_vowel(key) && (syllable.vowel != 0))
    {
        syllable.vowel = join(syllable.vowel, key);
    }
    else if (is_vowel(key) && (find(Starts, LENGTH(Starts), syllable.start) >= 0))
    {
        syllable.vowel = key;
    }
    else if (!is_vowel(key) && has_both)
    {
        uint32_t end = (syllable.end == 0) ? key : join(syllable.end, key);
        syllable.end = (find(Ends, ENDS, end) > 0) ? end : 0;
        syllable.start = (syllable.end != 0) ? syllable.start : 0;
    }
    else
    {
        syllable = (tSyllable){0, 0, 0};
    }

    bool has_joined = (syllable.vowel != 0) && ((syllable.start != 0) || !has_both);
    if (has_joined)
    {
        result[0] = put_together(syllable);
        return 1;
    }
    result[0] = (before != 0) ? before : key;
    result[1] = key;
    return (before != 0) ? 2 : 1;
}

uint32_t hangul_remove(uint32_t letter)
{
    tSyllable syllable = take_apart(letter);

    if (syllable.end != 0)
    {
        syllable.end = split(syllable.end).first;
    }
    else if (syllable.vowel != 0)
    {
        syllable.vowel = split(syllable.vowel).first;
    }
    else
    {
        return 0;
    }
    return put_together(syllable);
}
