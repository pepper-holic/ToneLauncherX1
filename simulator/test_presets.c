#include "esp_err.h"
#include "lvgl.h"
#include "control.h"
#include "display_performance.h"
#include "preset_favorites.h"
#include "test_tools.h"
#include "sim_screen.h"
#include "tests.h"

static int test_list(const char* directory)
{
    int failures = 0;

    run_for(500);
    save_screenshot(directory, "1_main");
    uint32_t children = lv_obj_get_child_cnt(lv_scr_act());

    if (sim_compact)
        interrupted_click(106, 418, 100, 110);
    else
        click(106, 418);
    save_screenshot(directory, "2_list");
    failures += check(lv_obj_get_child_cnt(lv_scr_act()) == children + 1, "List button opens the list");
    click(720, 33);
    failures += check(lv_obj_get_child_cnt(lv_scr_act()) == children, "Close button closes the list");
    failures += check(control_get_current_preset_order_index() == 2, "closing keeps the preset");

    click(106, 418);
    drag(300, 430, 90);
    drag(300, 430, 90);
    drag(300, 430, 90);
    drag(300, 430, 90);
    save_screenshot(directory, "3_list_scrolled");
    failures += check(control_get_current_preset_order_index() == 2, "scrolling doesn't select");
    click(300, 430);
    failures += check(control_get_current_preset_order_index() == 19, "last row selects preset 20");
    failures += check(lv_obj_get_child_cnt(lv_scr_act()) == children, "selecting closes the list");
    save_screenshot(directory, "4_selected");

    click(106, 418);
    save_screenshot(directory, "5_list_reopened");
    click(720, 33);
    return failures;
}

static int test_favorites(const char* directory)
{
    int failures = 0;
    uint32_t children = lv_obj_get_child_cnt(lv_scr_act());
    uint32_t preset = control_get_current_preset_order_index();

    click(106, 418);
    click(430, 33);
    save_screenshot(directory, "8_no_favorites");
    click(430, 33);
    click(730, 440);
    failures += check(preset_favorites_is_set(19), "star marks a favourite");
    failures += check(control_get_current_preset_order_index() == preset, "star doesn't select the preset");
    click(730, 370);
    save_screenshot(directory, "9_stars");
    click(430, 33);
    save_screenshot(directory, "10_favorites_only");
    click(300, 100);
    failures += check(control_get_current_preset_order_index() == 18, "favourites list selects the right preset");
    failures += check(lv_obj_get_child_cnt(lv_scr_act()) == children, "selecting a favourite closes the list");

    // back to the full list
    click(106, 418);
    click(430, 33);
    click(720, 33);
    return failures;
}

static int test_performance(const char* directory)
{
    int failures = 0;

    click(106, 418);
    click(580, 33);
    failures += check(display_performance_is_open(), "performance mode opens");
    save_screenshot(directory, "11_performance");
    click(650, 410);
    failures += check(control_get_current_preset_order_index() == 19, "next button");
    save_screenshot(directory, "12_performance_long_name");
    click(150, 410);
    failures += check(control_get_current_preset_order_index() == 18, "previous button");
    click(400, 410);
    failures += check(display_performance_is_open(), "a short press doesn't exit");
    control_request_preset_index(4);
    run_for(300);
    save_screenshot(directory, "13_performance_external_change");
    hold(400, 410, 800);
    failures += check(!display_performance_is_open(), "a long press exits");
    return failures;
}

int test_presets(const char* directory)
{
    int failures = 0;

    failures += test_list(directory);
    failures += test_favorites(directory);
    failures += test_performance(directory);
    return failures;
}
