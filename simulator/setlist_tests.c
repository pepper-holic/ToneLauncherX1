// The setlist and the language, part of module_tests.exe
#include <stdbool.h>
#include <stdio.h>
#include "setlist.h"
#include "ui_language.h"

static int failures;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

// the preset that comes next, -1 at the end
static int step(bool is_forward, bool is_loop)
{
    uint8_t preset;

    return setlist_step(is_forward, is_loop, &preset) ? preset : -1;
}

static bool holds(const char* expected)
{
    char text[SETLIST_MAX + 1] = "";

    for (int index = 0; index < setlist_get_count(); index++)
    {
        text[index] = (char)('0' + setlist_get(index));
    }
    for (int index = 0; index <= setlist_get_count(); index++)
    {
        if (text[index] != expected[index])
        {
            return false;
        }
    }
    return true;
}

static void test_steps(void)
{
    static const uint8_t Show[] = {4, 2, 4, 4, 7};
    uint8_t preset = 99;

    check(!setlist_start(3, &preset) && !setlist_is_started(), "an empty setlist can't be started");
    check(setlist_replace(Show, sizeof(Show)), "a setlist with repeats");
    check(setlist_start(3, &preset) && (preset == 4) && (setlist_get_position() == 0), "starts at the first one");
    check((step(true, false) == 2) && (step(true, false) == 4) && (step(true, false) == 4) && (step(true, false) == 7), "next goes through it");
    check((step(true, false) == -1) && (setlist_get_position() == 4), "stops at the end");
    check((step(true, true) == 4) && (setlist_get_position() == 0), "or starts again");
    check((step(false, false) == -1) && (step(false, true) == 7), "the same at the beginning");
    check((step(false, false) == 4) && (setlist_get_position() == 3), "previous goes back");

    setlist_stop();
    check(setlist_start(4, &preset) && (preset == 4) && (setlist_get_position() == 3), "goes on where it was");
    setlist_stop();
    check(setlist_start(7, &preset) && (preset == 7) && (setlist_get_position() == 4), "or at the current preset");
    check(!setlist_peek_next(false, &preset) && setlist_peek_next(true, &preset) && (preset == 4) && (setlist_get_position() == 4), "looking ahead doesn't move");
}

static void test_changes(void)
{
    static const uint8_t Show[] = {1, 2, 3, 4};
    uint8_t preset;

    setlist_replace(Show, sizeof(Show));
    check(!setlist_is_started(), "a new setlist isn't started");
    setlist_start(3, &preset);
    setlist_remove(0);
    check(holds("234") && (setlist_get_position() == 1), "the position follows when an earlier one goes");
    setlist_swap_with_next(1);
    check(holds("243") && (setlist_get_position() == 2), "and when it moves down");
    setlist_swap_with_next(1);
    check(holds("234") && (setlist_get_position() == 1), "and up");
    setlist_remove(1);
    check(holds("24") && (step(true, false) == 4), "without the current one, its successor is next");
    setlist_remove(9);
    setlist_swap_with_next(1);
    setlist_swap_with_next(255);
    check(holds("24"), "invalid places are ignored");
    setlist_start(2, &preset);
    setlist_remove(0);
    check((setlist_get_position() == -1) && (step(true, false) == 4), "also for the first one");
    setlist_remove(0);
    check(!setlist_is_started() && (setlist_get_count() == 0) && (step(true, true) == -1), "stops when nothing is left");
}

static void test_storage(void)
{
    static const uint8_t Bad[] = {1, 255};
    uint8_t large[SETLIST_MAX + 1] = {0};
    bool is_added = true;

    for (int index = 0; index < SETLIST_MAX; index++)
    {
        is_added &= setlist_add((uint8_t)(index % 9));
    }
    check(is_added && !setlist_add(1) && (setlist_get_count() == SETLIST_MAX), "full at the maximum");
    check(!setlist_replace(large, sizeof(large)) && !setlist_replace(Bad, sizeof(Bad)) && (setlist_get_count() == SETLIST_MAX), "wrong ones are refused");
    check(setlist_save() == ESP_OK, "saving the setlist");
    setlist_replace(NULL, 0);
    setlist_load();
    check((setlist_get_count() == SETLIST_MAX) && (setlist_get(10) == 1), "it is there after a restart");
    setlist_clear();
    setlist_load();
    check(setlist_get_count() == 0, "clearing is saved too");

    ui_language_load();
    check((ui_language_get() == LANGUAGE_NONE) && !ui_language_is_english(), "no language at first");
    ui_language_save(LANGUAGE_ENGLISH);
    ui_language_load();
    check(ui_language_is_english(), "the language is there after a restart");
}

int test_setlist(void)
{
    test_steps();
    test_changes();
    test_storage();
    return failures;
}
