#include <stdio.h>
#include <stdlib.h>
#include "esp_err.h"
#include "lvgl.h"
#include "control.h"
#include "display_knob_zoom.h"
#include "display_dialog.h"
#include "display_slider.h"
#include "fake_controller.h"
#include "screens.h"
#include "sim_screen.h"
#include "test_tools.h"
#include "tone_backup.h"
#include "tone_origin.h"
#include "tests.h"
#include "tonex_params.h"
#include "usb_comms.h"

static int test_zoom(const char* directory)
{
    int failures = 0;
    lv_obj_t* gain = objects.ui_amplifier_gain_slider;
    char name[32];

    lv_tabview_set_act(objects.ui_settings_tab_view, 2, LV_ANIM_OFF);
    run_for(300);

    // frames show the movement
    sim_pointer.x = 100;
    sim_pointer.y = 225;
    sim_is_pressed = true;
    run_for(60);
    for (int frame = 0; frame < 6; frame++)
    {
        run_for(45);
        snprintf(name, sizeof(name), "zoom_%d", frame);
        save_screenshot(directory, name);
    }
    failures += check(display_knob_zoom_is_open(), "holding a knob shows its adjustment control");
    uint32_t sent = fake_controller_sent_values();
    slide(229);
    failures += check(lv_slider_get_value(gain) == 50, "a trembling finger changes nothing");
    release();
    failures += check(!display_knob_zoom_is_open(), "letting go closes it");
    failures += check((lv_slider_get_value(gain) == 50) && (fake_controller_sent_values() == sent), "and sends nothing if it wasn't turned");
    save_screenshot(directory, "zoom_closed");

    press(100, 225);
    slide(157);
    save_screenshot(directory, "zoom_turned");
    int32_t turned = lv_slider_get_value(gain);
    lv_obj_t* control = lv_obj_get_child(objects.settings, -1);
    if (sim_compact)
    {
        failures += check(lv_obj_check_type(control, &lv_label_class) &&
            lv_obj_get_height(control) <= lv_obj_get_height(lv_tabview_get_tab_btns(objects.ui_settings_tab_view)) &&
            (int)(atof(lv_label_get_text(control)) * 10 + 0.5) == turned,
            "compact knob shows the current number in the tab bar");
    }
    else
        failures += check(!lv_obj_check_type(control, &lv_label_class), "4.3B keeps the zoom overlay");
    failures += check((turned >= 68) && (turned <= 72), "60 pixels up is 2.0 more");
    failures += check(is_screen_complete(), "turning leaves nothing behind");
    release();
    failures += check(!display_knob_zoom_is_open() && (lv_slider_get_value(gain) == turned), "letting go keeps the new value");
    failures += check(fake_controller_last_sent_value() == turned, "release sends the value");
    drag_knob(100, 225, 293);
    failures += check(LV_ABS(lv_slider_get_value(gain) - 50) <= 2, "down is less");
    drag_knob(100, 225, 5);
    failures += check(lv_slider_get_value(gain) == 100, "stops at the maximum");

    // no waiting between two knobs
    sim_pointer.y = 225;
    sim_is_pressed = true;
    run_for(40);
    sim_pointer.y = 265;
    run_for(60);
    failures += check(display_knob_zoom_is_open(), "moving down at once opens it without waiting");
    sim_is_pressed = false;
    run_for(40);
    press(100, 225);
    failures += check(display_knob_zoom_is_open(), "a knob can be touched while the last one still closes");
    release();
    click(100, 225);
    run_for(300);
    failures += check(!display_knob_zoom_is_open(), "a tap leaves nothing open");

    press(100, 225);
    slide(265);
    int32_t before_change = lv_slider_get_value(gain);
    control_request_preset_index(7);
    run_for(600);
    failures += check(!display_knob_zoom_is_open(), "changing the preset closes the zoom");
    slide(165);
    release();
    failures += check(lv_slider_get_value(gain) == before_change, "the old value isn't sent to the new preset");
    return failures;
}

static int test_knob_toolbar(void)
{
    int failures = 0;
    const int columns[] = {100, 250};
    for (int i = 0; i < 2; i++)
    {
        int x = columns[i];
        press(x, 190);
        slide(335);
        sim_is_pressed = false;
        run_for(i ? 300 : 120);
        // A new contact at the end of a downward stroke may last past the guard.
        hold(x, 450, 550);
        failures += check(lv_obj_get_child_cnt(lv_layer_top()) == 0,
            i ? "toolbar Undo ignores a broken knob stroke" : "toolbar Reset ignores a broken knob stroke");
        display_dialog_close();
        run_for(600);
        click(x, 450);
        failures += check(lv_obj_get_child_cnt(lv_layer_top()) != 0, "toolbar accepts a separate tap after a turn");
        display_dialog_close();
        run_for(300);
    }
    return failures;
}

static int test_numeric_entry(void)
{
    int failures = 0;
    lv_obj_t* gain = objects.ui_amplifier_gain_slider;
    lv_area_t label;
    lv_obj_get_coords(objects.ui_amplifier_gain_value, &label);
    int x = (label.x1 + label.x2) / 2;
    int y = (label.y1 + label.y2) / 2;
    uint32_t entries = fake_controller_value_entries();
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    run_for(300);

    if (!sim_compact)
    {
        click(x, y);
        lv_event_send(objects.ui_settings_keyboard, LV_EVENT_READY, NULL);
        return check(fake_controller_value_entries() == entries + 1, "4.3B still opens numeric entry on a tap");
    }

    // A fingertip can roll sideways on contact before settling on the dial.
    sim_pointer = (lv_point_t){x, 190};
    sim_is_pressed = true;
    run_for(45);
    sim_pointer.x += 26;
    run_for(900);
    failures += check(display_knob_zoom_tracking_touch() && lv_slider_get_value(gain) == 50,
        "holding after sideways drift grabs the knob without changing it");
    sim_pointer.x += 110;
    run_for(100);
    slide(122);
    failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 2 &&
        lv_slider_get_value(gain) == 70, "held knob keeps control across a sideways move and turns vertically");
    release();
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    run_for(300);

    sim_pointer = (lv_point_t){x, 190};
    sim_is_pressed = true;
    run_for(45);
    sim_pointer.x += 24;
    run_for(30);
    sim_pointer.y -= 68;
    run_for(60);
    failures += check(lv_slider_get_value(gain) == 70, "early sideways drift does not veto a vertical turn");
    release();
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    run_for(300);

    // A missing sample before the hold threshold must not reset the origin.
    sim_pointer = (lv_point_t){x, 190};
    sim_is_pressed = true;
    run_for(60);
    sim_is_pressed = false;
    run_for(35);
    sim_pointer.y = 122;
    sim_is_pressed = true;
    run_for(180);
    failures += check(display_knob_zoom_tracking_touch() && lv_slider_get_value(gain) == 70,
        "brief gap during initial press preserves the original knob position");
    release();
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    run_for(300);

    // A busy panel may sample only the start and end of a fast stroke.
    sim_pointer = (lv_point_t){x, 225};
    sim_is_pressed = true;
    run_for(60);
    sim_pointer.y = 157;
    run_for(60);
    release();
    failures += check(lv_slider_get_value(gain) == 70 && fake_controller_last_sent_value() == 70,
        "fast knob stroke keeps the first movement");
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    run_for(300);
    sim_pointer = (lv_point_t){x, 190};
    sim_is_pressed = true;
    run_for(60);
    sim_pointer.x += 10;
    run_for(30);
    sim_pointer.y = 258;
    run_for(60);
    release();
    failures += check(lv_slider_get_value(gain) == 30, "small sideways wobble still allows a downward knob stroke");
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    run_for(300);

    press(x, 190);
    slide(y + 45);
    release();
    failures += check(fake_controller_value_entries() == entries, "dragging through the label bypasses numeric entry");
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    run_for(300);
    press(x, 190);
    slide(240);
    int before = lv_slider_get_value(gain);
    sim_is_pressed = false;
    run_for(40);
    sim_pointer.y = y;
    sim_is_pressed = true;
    run_for(90);
    release();
    failures += check(fake_controller_value_entries() == entries, "interrupted knob drag cannot open numeric entry");
    failures += check(lv_slider_get_value(gain) < before &&
        fake_controller_last_sent_value() == lv_slider_get_value(gain), "interrupted knob drag continues and sends the final value");

    // A longer gap ends the turn, but the tail of the touch is still not a tap.
    press(x, 190);
    slide(240);
    sim_is_pressed = false;
    run_for(120);
    click(x, y);
    failures += check(fake_controller_value_entries() == entries, "recontact just after a turn cannot open numeric entry");

    // The panel may report the end of a stroke as a fresh contact after the guard expires.
    press(x, 190);
    slide(240);
    sim_is_pressed = false;
    run_for(300);
    click(x, y);
    failures += check(fake_controller_value_entries() == entries, "late recontact over the label cannot open numeric entry");

    press(x, y);
    slide(y - 55);
    slide(y);
    release();
    failures += check(fake_controller_value_entries() == entries, "leaving and returning cancels numeric entry");
    press(x, y);
    run_for(300);
    failures += check(fake_controller_value_entries() == entries, "numeric entry waits for release");
    release();
    failures += check(fake_controller_value_entries() == entries + 1, "a stationary hold opens numeric entry once");
    failures += check(lv_obj_is_visible(objects.ui_settings_dialog), "long press shows numeric dialog on release");
    lv_event_send(objects.ui_settings_keyboard, LV_EVENT_READY, NULL);
    run_for(300);
    sim_pointer = (lv_point_t){x, y};
    sim_is_pressed = true;
    run_for(60);
    sim_pointer.x += 16;
    run_for(60);
    release();
    failures += check(fake_controller_value_entries() == entries + 2 && lv_obj_is_visible(objects.ui_settings_dialog),
        "tapping a number with slight jitter opens the keyboard");
    lv_event_send(objects.ui_settings_keyboard, LV_EVENT_READY, NULL);
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    return failures;
}

static int test_sending_while_turning(void)
{
    int failures = 0;
    lv_obj_t* gain = objects.ui_amplifier_gain_slider;
    lv_obj_t* volume = objects.ui_volume_slider;

    run_for(500);
    uint32_t sent = fake_controller_sent_values();
    turn_slider(gain, 20, 59);
    uint32_t sent_while_turning = fake_controller_sent_values() - sent;
    failures += check((sent_while_turning >= 6) && (sent_while_turning <= 9), "the sound follows, with a pause between the values");
    failures += check(display_slider_is_turning(), "old values of the pedal are not shown while turning");
    run_for(500);
    failures += check(fake_controller_last_sent_value() == 59, "the last value is always sent");
    failures += check(!display_slider_is_turning(), "turning ends");

    sent = fake_controller_sent_values();
    turn_slider(volume, -20, 0);
    failures += check(fake_controller_sent_values() == sent, "a global value isn't sent while turning");
    run_for(500);
    failures += check((fake_controller_sent_values() == sent + 1) && (fake_controller_last_sent_value() == 0), "a global value is sent once");

    turn_slider(gain, 60, 70);
    sent = fake_controller_sent_values();
    uint32_t preset = control_get_current_preset_order_index();
    control_request_preset_index((uint8_t)(preset + 1));
    failures += check(!display_slider_is_turning(), "a new preset is shown at once");
    run_for(500);
    failures += check(fake_controller_sent_values() == sent, "a turned value isn't sent to another preset");
    control_request_preset_index((uint8_t)preset);
    lv_slider_set_value(gain, 50, LV_ANIM_OFF);
    return failures;
}

static int test_eq(const char* directory)
{
    int failures = 0;

    lv_tabview_set_act(objects.ui_settings_tab_view, 3, LV_ANIM_OFF);
    usb_modify_parameter(TONEX_PARAM_EQ_BASS, 7);
    usb_modify_parameter(TONEX_PARAM_EQ_MID, 3);
    usb_modify_parameter(TONEX_PARAM_EQ_TREBLE, 6.5f);
    // Keep the startup Q. A zero Q freezes the curve even when the values change.
    failures += check(fake_controller_param(TONEX_PARAM_EQ_MIDQ) > 0, "the default EQ has a valid Mid Q");
    usb_modify_parameter(TONEX_PARAM_EQ_BASS_FREQ, 300);
    usb_modify_parameter(TONEX_PARAM_EQ_MID_FREQ, 750);
    usb_modify_parameter(TONEX_PARAM_EQ_TREBLE_FREQ, 1900);
    run_for(300);
    save_screenshot(directory, "eq_small");

    click(300, 360);
    run_for(200);
    save_screenshot(directory, "eq_large");
    // Sample the low end of the curve, away from the dots and labels.
    lv_color_t before[HEIGHT];
    for (int y = 90; y < 350; y++)
    {
        before[y] = sim_framebuffer[y * WIDTH + 70];
    }
    drag(295, 183, 120);
    run_for(100);
    failures += check((fake_controller_param(TONEX_PARAM_EQ_BASS) > 8.5f) && (fake_controller_param(TONEX_PARAM_EQ_MID) == 3), "dragging a dot changes only that band");
    bool redrawn = false;
    for (int y = 90; y < 350; y++)
    {
        redrawn |= before[y].full != sim_framebuffer[y * WIDTH + 70].full;
    }
    failures += check(redrawn, "dragging Bass redraws the EQ curve");
    float bass_freq = fake_controller_param(TONEX_PARAM_EQ_BASS_FREQ);
    failures += check(bass_freq == 300, "straight up keeps the frequency");
    run_for(600);
    swipe(425, 700, 277);
    run_for(600);
    failures += check(fake_controller_param(TONEX_PARAM_EQ_MID_FREQ) > 3000, "sideways changes the frequency");
    drag(560, 170, 470);
    run_for(600);
    failures += check(fake_controller_param(TONEX_PARAM_EQ_TREBLE) == 0, "stops at the end of the knob");
    save_screenshot(directory, "eq_dragged");
    failures += check(lv_slider_get_value(objects.ui_eq_treble_slider) == 0, "the knob follows the graph");
    failures += check(is_screen_complete(), "the graph leaves nothing behind");

    press(100, 434);
    failures += check(display_knob_zoom_is_open(), "holding a value opens the knob");
    save_screenshot(directory, "zoom_frequency");
    slide(366);
    release();
    failures += check(fake_controller_param(TONEX_PARAM_EQ_BASS_FREQ) > bass_freq + 80, "turning sends the frequency");
    failures += check(display_knob_zoom_is_open(), "it stays open when the finger is lifted");
    click(745, 30);
    failures += check(!display_knob_zoom_is_open(), "until Close");
    click(690, 434);
    run_for(300);
    failures += check(display_knob_zoom_is_open(), "a tap opens Q");
    save_screenshot(directory, "zoom_q");
    drag_knob(400, 100, 440);
    save_screenshot(directory, "zoom_q_turned");
    failures += check((lv_slider_get_value(objects.ui_eq_mid_qslider) == 2) && (fake_controller_last_sent_value() == 2), "it reaches and sends the lowest value");
    drag_knob(400, 300, 200);
    failures += check(lv_slider_get_value(objects.ui_eq_mid_qslider) > 8, "and a second touch turns it on from there");
    control_request_preset_index((control_get_current_preset_index() + 1) % 20);
    run_for(600);
    failures += check(!display_knob_zoom_is_open(), "another preset closes it");
    control_request_preset_index((control_get_current_preset_index() + 19) % 20);
    run_for(600);
    lv_obj_t *eq_overlay = lv_obj_get_child(objects.settings, -1);
    if (sim_compact)
    {
        sim_pointer = (lv_point_t){450, 200};
        sim_is_pressed = true;
        run_for(90);
        sim_pointer = (lv_point_t){610, 100};
        run_for(60);
        sim_is_pressed = false;
        run_for(40);
        sim_pointer = (lv_point_t){718, 30};
        sim_is_pressed = true;
        run_for(90);
        release();
        failures += check(lv_obj_is_visible(eq_overlay), "EQ drag across a missed sample cannot press Back");
        sim_pointer = (lv_point_t){750, 30};
        sim_is_pressed = true;
        run_for(100);
        sim_is_pressed = false;
        run_for(90);
        hold(752, 32, 500);
        failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 3,
            "graph Back recontact cannot select Global");
        click(750, 30);
        failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 7,
            "a separate tap still selects Global");
    }
    else
        click(718, 30);
    run_for(200);
    failures += check(!lv_obj_is_visible(eq_overlay), "Back works after EQ drag ends");
    return failures;
}

static int test_dynamics(const char* directory)
{
    int failures = 0;

    lv_tabview_set_act(objects.ui_settings_tab_view, 0, LV_ANIM_OFF);
    run_for(300);
    click(200, 360);
    run_for(200);
    save_screenshot(directory, "gate_graph");
    int32_t depth = lv_slider_get_value(objects.ui_noise_gate_depth_slider);
    // the dots are above each other at the threshold of -64
    swipe(291, 446, 227);
    run_for(500);
    int32_t threshold = lv_slider_get_value(objects.ui_noise_gate_threshold_slider);
    failures += check((threshold >= -46) && (threshold <= -42), "dragging sideways moves the threshold of the gate");
    failures += check(lv_slider_get_value(objects.ui_noise_gate_depth_slider) == depth, "and not the depth");
    save_screenshot(directory, "gate_graph_dragged");
    failures += check(is_screen_complete(), "the gate graph leaves nothing behind");
    click(718, 30);
    run_for(200);

    lv_tabview_set_act(objects.ui_settings_tab_view, 1, LV_ANIM_OFF);
    lv_slider_set_value(objects.ui_compressor_threshold_slider, -20, LV_ANIM_OFF);
    lv_slider_set_value(objects.ui_compressor_gain_slider, 0, LV_ANIM_OFF);
    run_for(300);
    save_screenshot(directory, "comp_small");
    click(200, 360);
    run_for(200);
    save_screenshot(directory, "comp_graph");
    drag(141, 263, 303);
    run_for(500);
    failures += check((lv_slider_get_value(objects.ui_compressor_gain_slider) < -6) && (lv_slider_get_value(objects.ui_compressor_threshold_slider) == -20),
        "dragging down lowers the gain of the compressor");
    press(130, 434);
    failures += check(display_knob_zoom_is_open(), "its value opens the knob");
    release();
    click(745, 30);
    click(718, 30);
    run_for(200);
    return failures;
}

static int test_echo(const char* directory)
{
    int failures = 0;

    lv_tabview_set_act(objects.ui_settings_tab_view, 5, LV_ANIM_OFF);
    lv_slider_set_value(objects.ui_delay_ts_slider, 400, LV_ANIM_OFF);
    lv_slider_set_value(objects.ui_delay_feedback_slider, 60, LV_ANIM_OFF);
    lv_slider_set_value(objects.ui_delay_mix_slider, 70, LV_ANIM_OFF);
    run_for(300);
    save_screenshot(directory, "delay_small");
    click(700, 350);
    run_for(200);
    save_screenshot(directory, "delay_graph");
    // the first echo
    swipe(211, 351, 191);
    run_for(500);
    int32_t time = lv_slider_get_value(objects.ui_delay_ts_slider);
    failures += check((time >= 780) && (time <= 820), "dragging sideways moves the time of the delay");
    failures += check(lv_slider_get_value(objects.ui_delay_mix_slider) == 70, "and not the mix");
    lv_slider_set_value(objects.ui_delay_ts_slider, 400, LV_ANIM_OFF);
    run_for(300);
    // the second one
    drag(351, 255, 305);
    int32_t feedback = lv_slider_get_value(objects.ui_delay_feedback_slider);
    failures += check((feedback >= 25) && (feedback <= 32), "dragging down lowers the feedback");
    lv_obj_add_state(objects.ui_delay_ping_pong_switch, LV_STATE_CHECKED);
    lv_obj_add_state(objects.ui_delay_sync_switch, LV_STATE_CHECKED);
    lv_dropdown_set_selected(objects.ui_delay_ts_dropdown, 9);
    lv_slider_set_range(objects.ui_bpm_slider, 40, 240);
    lv_slider_set_value(objects.ui_bpm_slider, 120, LV_ANIM_OFF);
    lv_slider_set_value(objects.ui_delay_feedback_slider, 70, LV_ANIM_OFF);
    run_for(300);
    save_screenshot(directory, "delay_ping_pong");
    failures += check(is_screen_complete(), "the delay graph leaves nothing behind");
    lv_obj_clear_state(objects.ui_delay_ping_pong_switch, LV_STATE_CHECKED);
    lv_obj_clear_state(objects.ui_delay_sync_switch, LV_STATE_CHECKED);
    click(718, 30);

    lv_tabview_set_act(objects.ui_settings_tab_view, 6, LV_ANIM_OFF);
    lv_slider_set_range(objects.ui_reverb_predelay_slider, 0, 500);
    lv_slider_set_value(objects.ui_reverb_predelay_slider, 120, LV_ANIM_OFF);
    lv_slider_set_range(objects.ui_reverb_time_slider, 0, 10);
    lv_slider_set_value(objects.ui_reverb_time_slider, 6, LV_ANIM_OFF);
    lv_slider_set_range(objects.ui_reverb_mix_slider, 0, 100);
    lv_slider_set_value(objects.ui_reverb_mix_slider, 60, LV_ANIM_OFF);
    run_for(300);
    save_screenshot(directory, "reverb_small");
    click(400, 350);
    run_for(200);
    save_screenshot(directory, "reverb_graph");
    // A short horizontal movement should count, but touch jitter should not.
    swipe(440, 450, 353);
    failures += check(lv_slider_get_value(objects.ui_reverb_time_slider) == 6, "Time dot ignores jitter");
    swipe(440, 460, 353);
    failures += check(lv_slider_get_value(objects.ui_reverb_time_slider) == 7, "short Reverb drag changes Time by one");
    swipe(490, 470, 353);
    failures += check(lv_slider_get_value(objects.ui_reverb_time_slider) == 6, "short Reverb drag also shortens Time");
    failures += check(lv_slider_get_value(objects.ui_reverb_predelay_slider) == 120 &&
        lv_slider_get_value(objects.ui_reverb_mix_slider) == 60, "Time dot leaves Pre-Delay and Mix unchanged");
    if (sim_compact)
    {
        sim_pointer = (lv_point_t){440, 353};
        sim_is_pressed = true;
        run_for(90);
        sim_is_pressed = false;
        run_for(40);
        sim_pointer.x = 540;
        sim_is_pressed = true;
        run_for(90);
        release();
        failures += check(lv_slider_get_value(objects.ui_reverb_time_slider) == 8, "Time dot continues across a missed sample");
        lv_slider_set_value(objects.ui_reverb_time_slider, 6, LV_ANIM_OFF);
        run_for(300);
    }
    // the end of the tail
    swipe(440, 580, 353);
    run_for(500);
    failures += check(lv_slider_get_value(objects.ui_reverb_time_slider) >= 8, "dragging the end makes the reverb longer");
    failures += check(is_screen_complete(), "the reverb graph leaves nothing behind");
    if (sim_compact)
    {
        lv_obj_t* overlay = lv_obj_get_child(objects.settings, -1);
        for (int i = 0; i < 2; i++)
        {
            if (i)
            {
                lv_tabview_set_act(objects.ui_settings_tab_view, 6, LV_ANIM_OFF);
                run_for(300);
                click(400, 350);
            }
            press(750, 45);
            run_for(500);
            failures += check(lv_obj_is_visible(overlay), "Reverb stays open while Back is held");
            sim_is_pressed = false;
            run_for(i ? 310 : 90);
            sim_pointer.y = i ? 45 : 80;
            sim_is_pressed = true;
            run_for(600);
            sim_is_pressed = false;
            run_for(600);
            failures += check(!lv_obj_is_visible(overlay) && lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 6,
                i ? "Reverb Back rejects late recontact after a hold" : "Reverb Back protects the bottom of Global");
            click(750, 45);
            failures += check(lv_tabview_get_tab_act(objects.ui_settings_tab_view) == 7, "Global works after Reverb Back is released");
        }
    }
    else
        click(718, 30);
    run_for(200);
    return failures;
}

static void tap(uint32_t time)
{
    sim_pointer.x = 100;
    sim_pointer.y = 225;
    sim_is_pressed = true;
    run_for(time);
    sim_is_pressed = false;
    run_for(100);
}

static int test_double_tap(void)
{
    int failures = 0;
    uint16_t preset = (uint16_t)control_get_current_preset_index();

    lv_tabview_set_act(objects.ui_settings_tab_view, 2, LV_ANIM_OFF);
    run_for(600);
    lv_obj_set_user_data(objects.ui_amplifier_gain_value, (void*)(uintptr_t)TONEX_PARAM_MODEL_GAIN);
    usb_modify_parameter(TONEX_PARAM_MODEL_GAIN, 3);
    tone_origin_load();
    tap(50);
    tap(50);
    failures += check(fake_controller_param(TONEX_PARAM_MODEL_GAIN) == 3, "without a first value nothing changes");
    tone_backup_note_name(preset, "Tapped");
    failures += check(tone_origin_keep_current(preset, "Tapped"), "the preset has first values");

    usb_modify_parameter(TONEX_PARAM_MODEL_GAIN, 8);
    run_for(600);
    tap(50);
    run_for(600);
    tap(50);
    failures += check(fake_controller_param(TONEX_PARAM_MODEL_GAIN) == 8, "two slow taps change nothing");
    run_for(600);
    tap(50);
    tap(50);
    failures += check(fake_controller_param(TONEX_PARAM_MODEL_GAIN) == 3, "two quick taps bring the first value back");
    usb_modify_parameter(TONEX_PARAM_MODEL_GAIN, 8);
    run_for(600);
    tap(180);
    tap(180);
    failures += check(fake_controller_param(TONEX_PARAM_MODEL_GAIN) == 3, "also if the knob had started to grow");
    usb_modify_parameter(TONEX_PARAM_MODEL_GAIN, 8);
    run_for(600);
    tap(500);
    tap(500);
    failures += check(fake_controller_param(TONEX_PARAM_MODEL_GAIN) == 8, "holding it twice doesn't");
    usb_modify_parameter(TONEX_PARAM_MODEL_GAIN, 0);
    run_for(600);
    return failures;
}

int test_knobs(const char* directory)
{
    int failures = 0;

    failures += test_zoom(directory);
    if (sim_compact)
        failures += test_knob_toolbar();
    failures += test_numeric_entry();
    failures += test_double_tap();
    failures += test_front_panel(directory);
    failures += test_sending_while_turning();
    failures += test_eq(directory);
    failures += test_dynamics(directory);
    failures += test_echo(directory);
    return failures;
}
