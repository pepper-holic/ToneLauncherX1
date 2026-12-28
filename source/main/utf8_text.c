#include <stdint.h>
#include <string.h>
#include "utf8_text.h"

static int count_following_bytes(uint8_t first)
{
    if (first < 0x80)
    {
        return 0;
    }
    if ((first >= 0xC2) && (first <= 0xDF))
    {
        return 1;
    }
    if ((first & 0xF0) == 0xE0)
    {
        return 2;
    }
    return ((first >= 0xF0) && (first <= 0xF4)) ? 3 : -1;
}

// 0 if it isn't valid
static int get_letter_length(const uint8_t* text)
{
    int following = count_following_bytes(text[0]);

    for (int index = 1; index <= following; index++)
    {
        // also stops at the end of the text
        if ((text[index] & 0xC0) != 0x80)
        {
            return 0;
        }
    }

    // too long forms, surrogates, and numbers that are too high
    if (((text[0] == 0xE0) && (text[1] < 0xA0)) || ((text[0] == 0xED) && (text[1] > 0x9F))
        || ((text[0] == 0xF0) && (text[1] < 0x90)) || ((text[0] == 0xF4) && (text[1] > 0x8F)))
    {
        return 0;
    }
    return following + 1;
}

void utf8_text_cut(char* text, size_t size)
{
    size_t end = size - 1;

    if (strlen(text) <= end)
    {
        return;
    }
    while ((end > 0) && (((uint8_t)text[end] & 0xC0) == 0x80))
    {
        end--;
    }
    text[end] = 0;
}

void utf8_text_repair(char* text)
{
    uint8_t* next = (uint8_t*)text;

    while (*next != 0)
    {
        int length = get_letter_length(next);

        if (length == 0)
        {
            *next = '?';
            length = 1;
        }
        next += length;
    }
}
