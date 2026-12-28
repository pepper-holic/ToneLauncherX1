// Korean letters that are typed key by key
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "hangul_input.h"

#define MAX_LETTERS     16
#define FIRST_SYLLABLE  0xAC00
#define LAST_SYLLABLE   0xD7A3
#define TAKE_BACK       L'<'

static bool is_typed(const wchar_t* keys, const wchar_t* expected)
{
    uint32_t text[MAX_LETTERS] = {0};
    int length = 0;

    for (; *keys != 0; keys++)
    {
        uint32_t before = (length > 0) ? text[length - 1] : 0;
        length -= (length > 0) ? 1 : 0;
        if (*keys == TAKE_BACK)
        {
            text[length] = hangul_remove(before);
            length += (text[length] != 0) ? 1 : 0;
            continue;
        }
        uint32_t result[2];
        int count = hangul_add(before, *keys, result);
        for (int index = 0; index < count; index++)
        {
            text[length++] = result[index];
        }
    }
    bool is_equal = length == (int)wcslen(expected);
    for (int index = 0; is_equal && (index < length); index++)
    {
        is_equal = text[index] == (uint32_t)expected[index];
    }
    return is_equal;
}

// takes each syllable apart key by key, and types it again
static bool is_every_syllable_typed(void)
{
    for (uint32_t syllable = FIRST_SYLLABLE; syllable <= LAST_SYLLABLE; syllable++)
    {
        uint32_t steps[MAX_LETTERS];
        int count = 0;
        for (uint32_t rest = syllable; rest != 0; rest = hangul_remove(rest))
        {
            steps[count++] = rest;
        }

        uint32_t text = steps[--count];
        while (count-- > 0)
        {
            bool is_found = false;
            for (uint32_t key = HANGUL_FIRST_KEY; !is_found && (key <= HANGUL_LAST_KEY); key++)
            {
                uint32_t result[2];
                is_found = (hangul_add(text, key, result) == 1) && (result[0] == steps[count]);
            }
            if (!is_found)
            {
                return false;
            }
            text = steps[count];
        }
    }
    return true;
}

int test_hangul(void)
{
    static const struct
    {
        const wchar_t* keys;
        const wchar_t* expected;
    } Words[] =
    {
        {L"ㅎㅏㄴㄱㅡㄹ", L"한글"}, {L"ㄷㅏㄹㄱㅣ", L"달기"}, {L"ㄷㅏㄹㄱㅇㅣ", L"닭이"}, {L"ㅇㅗㅏㄴ", L"완"}, {L"ㅂㅏㅃㅏ", L"바빠"}, {L"ㅇㅣㅆㅇㅓ", L"있어"},
        {L"ㅇㅣㅆㅓ", L"이써"}, {L"ㄱㅅ", L"ㄱㅅ"}, {L"ㅠㅠ", L"ㅠㅠ"}, {L"ㅋㅋㅋ", L"ㅋㅋㅋ"}, {L"ㅗㅏㄱ", L"ㅘㄱ"}, {L"ㄱㅏㅏ", L"가ㅏ"}, {L"ㄷㅏㄹㄱ<", L"달"},
        {L"ㄷㅏㄹㄱ<<<", L"ㄷ"}, {L"ㄷㅏㄹㄱ<<<<", L""}, {L"ㅇㅡㅣ<", L"으"}, {L"ㄱㅏㄱㅅㅅ", L"갃ㅅ"}, {L"ㄱㅏㄸ", L"가ㄸ"}
    };
    int failures = 0;

    for (int index = 0; index < (int)(sizeof(Words) / sizeof(Words[0])); index++)
    {
        bool passed = is_typed(Words[index].keys, Words[index].expected);
        printf("%s: typing Korean %d\n", passed ? "PASS" : "FAIL", index);
        failures += passed ? 0 : 1;
    }
    bool passed = is_every_syllable_typed();
    printf("%s: every Korean syllable can be typed\n", passed ? "PASS" : "FAIL");
    return failures + (passed ? 0 : 1);
}
