#include <stdio.h>
#include "esp_err.h"
#include "lvgl.h"
#include "actions.h"
#include "control.h"
#include "display_knob_zoom.h"
#include "fake_controller.h"
#include "screens.h"
#include "tone_snapshot.h"
#include "test_tools.h"
#include "tone_origin.h"
#include "tests.h"

static void save_settings_tabs(const char* directory)
{
    char name[32];

    for (int tab = 0; tab < 8; tab++)
    {
        lv_tabview_set_act(objects.ui_settings_tab_view, tab, LV_ANIM_OFF);
        run_for(300);
        snprintf(name, sizeof(name), "tab_%d", tab);
        save_screenshot(directory, name);
    }
    lv_tabview_set_act(objects.ui_settings_tab_view, 0, LV_ANIM_OFF);
    run_for(300);
}

static int test_chain_order(const char* directory)
{
    int failures = 0;
    lv_obj_t* post_switches[] = {objects.ui_eq_post_switch, objects.ui_modulation_post_switch, objects.ui_delay_post_switch, objects.ui_reverb_post_switch};

    for (int index = 0; index < 4; index++)
    {
        lv_obj_add_state(post_switches[index], LV_STATE_CHECKED);
    }
    run_for(300);

    lv_obj_t* enabled[] = {objects.ui_noise_gate_switch, objects.ui_amp_enable_switch, objects.ui_modulation_enable_switch, objects.ui_reverb_enable_switch};
    for (int index = 0; index < 4; index++)
    {
        lv_obj_add_state(enabled[index], LV_STATE_CHECKED);
    }
    run_for(300);
    save_screenshot(directory, "chain_on");
    for (int index = 0; index < 4; index++)
    {
        lv_obj_clear_state(enabled[index], LV_STATE_CHECKED);
    }

    // gate, comp, amp, eq, mod, delay, reverb
    click(250, 40);
    failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 2, "Post moves effects behind the amplifier");
    save_screenshot(directory, "chain_post");
    click(550, 40);
    failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 5, "touching follows the new order");

    for (int index = 0; index < 4; index++)
    {
        lv_obj_clear_state(post_switches[index], LV_STATE_CHECKED);
    }
    run_for(300);
    return failures;
}

int test_front_panel(const char* directory)
{
    int failures = 0;
    bool was_on = lv_obj_has_state(objects.ui_amp_enable_switch, LV_STATE_CHECKED);

    click(742, 185);
    failures += check(lv_obj_has_state(objects.ui_amp_enable_switch, LV_STATE_CHECKED) != was_on, "the lamp toggles Enable");
    save_screenshot(directory, "lamp_toggled");
    click(742, 185);
    failures += check(lv_obj_has_state(objects.ui_amp_enable_switch, LV_STATE_CHECKED) == was_on, "and toggles it back");
    save_screenshot(directory, "chain_pre");
    click(450, 40);
    failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 3, "touching the EQ pedal opens the EQ");
    failures += test_chain_order(directory);
    return failures;
}

// starts on a knob, which must not open. The next tab after the delay is the reverb, but the next effect is the EQ
static int test_swipe(void)
{
    int failures = 0;

    lv_tabview_set_act(objects.ui_settings_tab_view, 5, LV_ANIM_OFF);
    run_for(300);
    swipe(380, 180, 185);
    failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 3, "swiping left opens the next effect of the chain");
    failures += check(!display_knob_zoom_is_open(), "swiping does not open a knob");
    swipe(180, 380, 185);
    failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 5, "swiping right goes back");
    return failures;
}

static int test_stomp_switch(const char* directory)
{
    int failures = 0;
    bool was_on = lv_obj_has_state(objects.ui_delay_enable_switch, LV_STATE_CHECKED);

    lv_tabview_set_act(objects.ui_settings_tab_view, 5, LV_ANIM_OFF);
    run_for(300);
    click(736, 260);
    save_screenshot(directory, "stomp");
    failures += check(lv_obj_has_state(objects.ui_delay_enable_switch, LV_STATE_CHECKED) != was_on, "the stomp switch toggles Enable");
    press(140, 185);
    save_screenshot(directory, "zoom_delay");
    release();
    return failures;
}

#define UNDO_X          90
#define ROW_SELECTED    (-210)      // from the middle of Cancel
#define ROW_EFFECT      (-138)
#define ROW_PRESET      (-66)

// returns the height of Cancel, 0 if nothing is open
static int open_undo(void)
{
    lv_area_t box;

    click(UNDO_X, 450);
    lv_obj_t* backdrop = lv_obj_get_child(lv_layer_top(), 0);
    if (backdrop == NULL)
    {
        return 0;
    }
    lv_obj_get_coords(lv_obj_get_child(backdrop, 0), &box);
    return box.y2 - 30;
}

static int test_undo(const char* directory)
{
    int failures = 0;

    lv_tabview_set_act(objects.ui_settings_tab_view, TONE_EFFECT_EQ, LV_ANIM_OFF);
    run_for(200);
    save_screenshot(directory, "6_settings");
    int cancel = open_undo();
    save_screenshot(directory, "14_undo");
    if (cancel == 0)
    {
        return check(false, "Undo asks which tone");
    }
    uint32_t groups = fake_controller_last_reset_groups();

    click(400, cancel);
    failures += check((lv_obj_get_child_cnt(lv_layer_top()) == 0) && (fake_controller_tone_restores() == 0)
        && (fake_controller_reset_effect() == -1), "Cancel changes nothing");
    open_undo();
    click(400, cancel + ROW_SELECTED);
    failures += check((fake_controller_tone_restores() == 1) && (fake_controller_reset_effect() == -1), "the first choice is the tone of the selection");
    open_undo();
    click(400, cancel + ROW_EFFECT);
    failures += check(fake_controller_reset_effect() == TONE_EFFECT_EQ, "the second one is only the EQ on its page");

    uint32_t order_index = control_get_current_preset_order_index();
    for (int row = ROW_SELECTED; row <= ROW_PRESET; row += ROW_PRESET - ROW_SELECTED)
    {
        open_undo();
        control_request_preset_index((uint8_t)(order_index + 1));
        click(400, cancel + row);
        failures += check((fake_controller_tone_restores() == 1) && (fake_controller_reset_effect() == TONE_EFFECT_EQ),
            "nothing comes back if the preset has changed meanwhile");
        control_request_preset_index((uint8_t)order_index);
        run_for(4000);
    }
    open_undo();
    click(400, cancel + ROW_PRESET);
    failures += check(fake_controller_reset_effect() == TONE_EFFECT_ALL, "the third one is the whole preset");
    failures += check((lv_obj_get_child_cnt(lv_layer_top()) == 0) && (fake_controller_last_reset_groups() == groups), "the settings stay");

    lv_tabview_set_act(objects.ui_settings_tab_view, TONE_EFFECT_ALL, LV_ANIM_OFF);
    run_for(200);
    cancel = open_undo();
    save_screenshot(directory, "undo_global");
    click(400, cancel - 138);
    failures += check(fake_controller_tone_restores() == 2, "Global has no line for an effect");
    lv_tabview_set_act(objects.ui_settings_tab_view, TONE_EFFECT_EQ, LV_ANIM_OFF);
    run_for(200);
    return failures;
}

static int test_reference_tone(const char* directory)
{
    int failures = 0;

    click(245, 450);
    save_screenshot(directory, "save_settings");
    failures += check(fake_controller_kept_tones() == 0, "Save asks first");
    click(400, 335);
    failures += check(fake_controller_kept_tones() == 1, "then the tone is saved");
    return failures;
}

static int test_compare_and_copy(const char* directory)
{
    int failures = 0;
    lv_area_t box;

    lv_tabview_set_act(objects.ui_settings_tab_view, TONE_EFFECT_EQ, LV_ANIM_OFF);
    run_for(200);
    click(365, 450);
    run_for(300);
    save_screenshot(directory, "compare");
    failures += check(tone_snapshot_get_compare_side() == COMPARE_A, "A / B switches to the other tone");
    click(485, 450);
    lv_obj_t* backdrop = lv_obj_get_child(lv_layer_top(), 0);
    failures += check(backdrop != NULL, "Copy opens a popup");
    if (backdrop == NULL)
    {
        return failures;
    }
    lv_obj_get_coords(lv_obj_get_child(backdrop, 0), &box);
    click(400, box.y2 - 60 - 36);
    failures += check((lv_obj_get_child_cnt(lv_layer_top()) == 0) && (fake_controller_pasted_effect() == -1), "the first choice copies");
    run_for(4000);
    click(485, 450);
    save_screenshot(directory, "paste");
    lv_obj_get_coords(lv_obj_get_child(lv_obj_get_child(lv_layer_top(), 0), 0), &box);
    click(400, box.y2 - 60 - 36);
    failures += check(fake_controller_pasted_effect() == TONE_EFFECT_EQ, "then it can be pasted");
    return failures;
}

int test_settings(const char* directory)
{
    int failures = 0;

    action_show_settings_page(NULL);
    run_for(300);
    save_settings_tabs(directory);
    failures += test_knobs(directory);
    failures += test_features(directory);
    failures += test_swipe();
    failures += test_stomp_switch(directory);
    lv_tabview_set_act(objects.ui_settings_tab_view, 0, LV_ANIM_OFF);
    run_for(300);
    failures += test_undo(directory);
    failures += test_reference_tone(directory);
    failures += test_compare_and_copy(directory);
    return failures;
}

int run_tests(const char* directory)
{
    lv_obj_clear_flag(objects.ui_usb_status_ok, LV_OBJ_FLAG_HIDDEN);
    int failures = test_main(directory);
    failures += test_save(directory);
    failures += test_presets(directory);
    failures += test_stage(directory);

    failures += test_settings(directory);
    failures += test_robust();
    printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
