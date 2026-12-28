// Text with letters that are damaged or cut in half
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utf8_text.h"

#define ROUNDS  300000

static int failures;

static void check_repair(const char* text, const char* expected, const char* name)
{
    // its own memory, so that "build.bat check" finds a wrong access
    char* copy = malloc(strlen(text) + 1);

    strcpy(copy, text);
    utf8_text_repair(copy);
    bool passed = strcmp(copy, expected) == 0;
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
    free(copy);
}

static void check_cut(const char* text, size_t size, const char* expected, const char* name)
{
    char* copy = malloc(strlen(text) + 1);

    strcpy(copy, text);
    utf8_text_cut(copy, size);
    bool passed = strcmp(copy, expected) == 0;
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
    free(copy);
}

int test_utf8(void)
{
    check_cut("abc", 4, "abc", "a text that just fits stays");
    check_cut("abcd", 4, "abc", "a long text is cut");
    check_cut("\xED\x86\xA4\xED\x86\xA4", 7, "\xED\x86\xA4\xED\x86\xA4", "two Korean letters fit");
    check_cut("\xED\x86\xA4\xED\x86\xA4", 6, "\xED\x86\xA4", "half a Korean letter is left out");
    check_cut("\xED\x86\xA4", 2, "", "not even one letter");
    check_repair("", "", "empty text");
    check_repair("Clean Twin", "Clean Twin", "plain text");
    check_repair("\xED\x86\xA4 \xC3\xA9 \xF0\x9F\x8E\xB8", "\xED\x86\xA4 \xC3\xA9 \xF0\x9F\x8E\xB8", "Korean, an accent and a guitar stay");
    check_repair("A\xED\x86", "A??", "a Korean letter that is cut off");
    check_repair("Caf\xE9 1", "Caf? 1", "a letter of an old character set");
    check_repair("\x80\xC0\xAF", "???", "bytes that never start a letter");
    check_repair("\xED\xA0\x80", "???", "a surrogate");
    check_repair("\xF5\x80\x80\x80", "????", "a number that is too high");

    // repairing it again must change nothing, so everything is valid after the first time
    bool is_stable = true;
    srand(5);
    for (int round = 0; round < ROUNDS; round++)
    {
        int length = rand() % 33;
        char* text = malloc(length + 1);
        char again[33];
        for (int index = 0; index < length; index++)
        {
            text[index] = (char)((rand() % 2) ? (0x80 | rand()) : (1 + rand() % 127));
        }
        text[length] = 0;
        utf8_text_repair(text);
        strcpy(again, text);
        utf8_text_repair(again);
        is_stable &= (strcmp(again, text) == 0) && ((int)strlen(text) == length);
        free(text);
    }
    printf("%s: random text is valid after the repair\n", is_stable ? "PASS" : "FAIL");
    return failures + (is_stable ? 0 : 1);
}
