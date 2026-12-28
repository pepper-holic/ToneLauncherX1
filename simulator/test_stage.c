// Lock and setlist of the performance mode, and the choice of the language
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "display_dialog.h"
#include "display_language.h"
#include "display_lock.h"
#include "display_performance.h"
#include "setlist.h"
#include "ui_language.h"
#include "test_tools.h"
#include "tests.h"

static int test_lock(const char* directory)
{
    int failures = 0;
    uint32_t preset = control_get_current_preset_order_index();

    click(710, 40);
    failures += check(display_lock_is_open(), "Lock button");
    save_screenshot(directory, "lock");
    click(650, 410);
    click(100, 280);
    swipe(600, 200, 100);
    hold(80, 40, 800);
    failures += check((control_get_current_preset_order_index() == preset) && display_lock_is_open(), "touches do nothing while it is locked");
    failures += check(lv_obj_get_child_cnt(lv_layer_top()) == 0, "and open nothing");
    control_request_preset_up();
    run_for(300);
    failures += check(control_get_current_preset_order_index() == preset + 1, "a footswitch still works");
    hold(400, 410, 800);
    failures += check(!display_lock_is_open() && display_performance_is_open(), "holding unlocks, and doesn't exit");
    click(150, 410);
    failures += check(control_get_current_preset_order_index() == preset, "touches work again");
    return failures;
}

static int test_setlist(const char* directory)
{
    int failures = 0;

    click(80, 40);
    save_screenshot(directory, "setlist_empty");
    click(625, 30);
    failures += check(!setlist_is_started(), "an empty setlist doesn't start");
    run_for(4000);

    // presets 5, 1, 3, 1
    click(600, 60 + 56 * 4 + 28);
    click(600, 60 + 28);
    click(600, 60 + 56 * 2 + 28);
    click(600, 60 + 28);
    failures += check((setlist_get_count() == 4) && (setlist_get(0) == 4) && (setlist_get(2) == 2) && (setlist_get(3) == 0), "tapping presets adds them");
    click(310, 60 + 56 * 2 + 28);
    failures += check((setlist_get(1) == 2) && (setlist_get(2) == 0), "up");
    click(362, 60 + 28);
    failures += check((setlist_get(0) == 2) && (setlist_get(1) == 4), "down");
    click(414, 60 + 56 * 3 + 28);
    failures += check(setlist_get_count() == 3, "remove");
    save_screenshot(directory, "setlist");

    click(625, 30);
    run_for(300);
    save_screenshot(directory, "performance_setlist");
    failures += check(setlist_is_started() && (control_get_current_preset_index() == 2), "Start selects the first one");
    click(650, 410);
    failures += check(control_get_current_preset_index() == 4, "Next follows the setlist");
    click(650, 410);
    run_for(300);
    save_screenshot(directory, "performance_last");
    click(650, 410);
    failures += check((control_get_current_preset_index() == 0) && (setlist_get_position() == 2), "and stops at its end");

    click(80, 40);
    save_screenshot(directory, "setlist_started");
    click(720, 30);
    hold(400, 410, 800);
    failures += check(!display_performance_is_open() && !setlist_is_started(), "leaving stops the setlist");
    return failures;
}

static int test_full_setlist(const char* directory)
{
    int failures = 0;

    display_performance_open();
    run_for(200);
    click(80, 40);
    for (int count = 0; count < SETLIST_MAX; count++)
    {
        click(600, 60 + 28);
    }
    failures += check(setlist_get_count() == SETLIST_MAX, "stops at the maximum");
    save_screenshot(directory, "setlist_full");
    click(495, 30);
    save_screenshot(directory, "setlist_clear");
    lv_area_t box;
    lv_obj_get_coords(lv_obj_get_child(lv_obj_get_child(lv_layer_top(), 0), 0), &box);
    click(box.x2 - 50, box.y2 - 30);
    failures += check(setlist_get_count() == 0, "Clear empties it");
    click(720, 30);
    hold(400, 410, 800);
    failures += check(!display_performance_is_open(), "all closed again");
    return failures;
}

static int test_language(const char* directory)
{
    int failures = 0;
    tLanguage language = ui_language_get();

    run_for(4000);
    display_language_open();
    run_for(200);
    save_screenshot(directory, "language");
    lv_area_t box;
    lv_obj_get_coords(lv_obj_get_child(lv_obj_get_child(lv_layer_top(), 0), 0), &box);
    click(box.x2 - 100, box.y2 - 110);
    failures += check(ui_language_get() == LANGUAGE_ENGLISH, "the right button is English");
    run_for(200);
    display_language_open();
    run_for(200);
    click(box.x1 + 100, box.y2 - 110);
    failures += check((ui_language_get() == LANGUAGE_KOREAN) && (lv_obj_get_child_cnt(lv_layer_top()) == 0), "the left one is Korean");
    ui_language_save(language);
    run_for(200);
    return failures;
}

int test_stage(const char* directory)
{
    int failures = 0;

    control_request_preset_index(10);
    display_performance_open();
    run_for(300);
    failures += test_lock(directory);
    failures += test_setlist(directory);
    failures += test_full_setlist(directory);
    failures += test_language(directory);
    return failures;
}
