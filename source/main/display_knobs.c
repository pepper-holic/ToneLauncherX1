/*
 Look of the settings screen, an amplifier and pedals: which parameter goes where
*/

#include "sdkconfig.h"


#include "lvgl.h"
#include "esp_err.h"
#include "screens.h"
#include "control.h"
#include "tonex_params.h"
#include "display_cabinet.h"
#include "display_chain.h"
#include "display_dynamics.h"
#include "display_echo.h"
#include "display_eq.h"
#include "display_front.h"
#include "display_knob_zoom.h"
#include "display_knobs.h"
#include "display_param.h"
#include "display_plate.h"
#include "display_skin.h"
#include "display_toggle.h"
#include "images/ui_images.h"

#define TAB_VIEW_HEIGHT         420
#define REFRESH_PERIOD_MS       100
#define TENTHS                  10
#define WHOLE                   1

// plates below the knobs
#define ROW_LEFT                24
#define SWITCH_WIDTH            136
#define POSITION_LEFT           560         // from the right
#define POSITION_BELOW_KNOB     526         // centered below the last of three knobs
#define CABINET_LEFT            178         // both together are centered on the cloth
#define CABINET_WIDTH           300
#define MICS_LEFT               486
#define WIDE_SWITCH_WIDTH       236
#define WIDE_SWITCH_STEP        246
#define WIDE_SWITCH_LEFT        36
#define MOD_BUTTONS_WIDTH       375
#define MOD_SYNC_LEFT           416
// the delay has the most switches
#define DELAY_MODEL_WIDTH       152
#define DELAY_SYNC_LEFT         180
#define DELAY_PING_PONG_LEFT    304
#define DELAY_POSITION_LEFT     428
#define DELAY_SWITCH_WIDTH      120
#define DELAY_GRAPH_LEFT        580
#define DELAY_GRAPH_WIDTH       196
#define REVERB_BUTTONS_WIDTH    324
#define REVERB_GRAPH_LEFT       356
#define REVERB_GRAPH_WIDTH      196
#define EQ_POSITION_LEFT        617         // centered below the last of four knobs

static void refresh(lv_timer_t* timer)
{
    if (lv_scr_act() == objects.settings)
    {
        display_front_refresh();
        display_toggle_refresh();
        display_chain_refresh();
        display_param_refresh();
        display_cabinet_refresh();
        display_eq_refresh();
        display_dynamics_refresh();
        display_echo_refresh();
        display_knob_zoom_refresh();
    }
}

static void add_position(lv_obj_t* old_label, lv_obj_t* old_switch, lv_coord_t x)
{
    display_toggle_add(old_label, old_switch, &(tToggleLook){"Position", "Pre", "Post", x, SWITCH_WIDTH});
}

static void create_gate(void)
{
    display_front_create(objects.ui_gate_tab, FINISH_GATE, true);
    display_front_add_knob(objects.ui_noise_gate_threshold_label, objects.ui_noise_gate_threshold_slider, objects.ui_noise_gate_threshold_value, WHOLE, 0, 3);
    display_front_add_knob(objects.ui_noise_gate_release_label, objects.ui_noise_gate_release_slider, objects.ui_noise_gate_release_value, WHOLE, 1, 3);
    display_front_add_knob(objects.ui_noise_gate_depth_label, objects.ui_noise_gate_depth_slider, objects.ui_noise_gate_depth_value, WHOLE, 2, 3);
    display_front_add_enable(objects.ui_noise_gate_enable_label, objects.ui_noise_gate_switch);
    add_position(objects.ui_noise_gate_post_label, objects.ui_noise_gate_post_switch, POSITION_BELOW_KNOB);
    display_dynamics_create(DYNAMICS_GATE);
}

static void create_compressor(void)
{
    display_front_create(objects.ui_compresssor_tab, FINISH_COMP, true);
    display_front_add_knob(objects.ui_compressor_threshold_label, objects.ui_compressor_threshold_slider, objects.ui_compressor_threshold_value, WHOLE, 0, 3);
    display_front_add_knob(objects.ui_compressor_attack_label, objects.ui_compressor_attack_slider, objects.ui_compressor_attack_value, WHOLE, 1, 3);
    display_front_add_knob(objects.ui_compressor_gain_label, objects.ui_compressor_gain_slider, objects.ui_compressor_gain_value, WHOLE, 2, 3);
    display_front_add_enable(objects.ui_compressor_enable_label, objects.ui_compressor_enable_switch);
    add_position(objects.ui_compressor_post_label, objects.ui_compressor_post_switch, POSITION_BELOW_KNOB);
    display_dynamics_create(DYNAMICS_COMP);
}

static void mics_clicked(lv_event_t* e)
{
    display_cabinet_open();
}

static void create_amplifier(void)
{
    display_front_create(objects.ui_amp_tab, FINISH_AMP, true);
    display_front_add_knob(objects.ui_amplifier_gain_label, objects.ui_amplifier_gain_slider, objects.ui_amplifier_gain_value, TENTHS, 0, 4);
    display_front_add_knob(objects.ui_amplifier_volume_label, objects.ui_amplifier_volume_slider, objects.ui_amplifier_volume_value, TENTHS, 1, 4);
    display_front_add_knob(objects.ui_amplifier_presense_label, objects.ui_amplifier_presense_slider, objects.ui_amplifier_presense_value, TENTHS, 2, 4);
    display_front_add_knob(objects.ui_amplifier_depth_label, objects.ui_amplifier_depth_slider, objects.ui_amplifier_depth_value, TENTHS, 3, 4);
    display_front_add_enable(objects.ui_amp_enable_label, objects.ui_amp_enable_switch);
    display_plate_add_list(objects.ui_amp_cab_label, objects.ui_cabinet_model_dropdown, CABINET_LEFT, CABINET_WIDTH);
    display_plate_add_button("Mics", MICS_LEFT, SWITCH_WIDTH, mics_clicked);
}

static void create_eq(void)
{
    display_front_create(objects.ui_eq_tab, FINISH_EQ, false);
    display_front_add_knob(objects.ui_eq_bass_label, objects.ui_eq_bass_slider, objects.ui_eq_bass_value, TENTHS, 0, 4);
    display_front_add_knob(objects.ui_eq_mid_label, objects.ui_eq_mid_slider, objects.ui_eq_mid_value, TENTHS, 1, 4);
    display_front_add_knob(objects.ui_eq_mid_qlabel, objects.ui_eq_mid_qslider, objects.ui_eq_mid_qvalue, TENTHS, 2, 4);
    display_front_add_knob(objects.ui_eq_treble_label, objects.ui_eq_treble_slider, objects.ui_eq_treble_value, TENTHS, 3, 4);
    add_position(objects.ui_eq_post_label, objects.ui_eq_post_switch, EQ_POSITION_LEFT);
    display_eq_create();
}

static void create_modulation(void)
{
    static const char* const Models[] = {"Chorus", "Tremolo", "Phaser", "Flanger", "Rotary"};

    display_front_create(objects.ui_modulation_tab, FINISH_MOD, true);
    display_front_add_knob(objects.ui_modulation_param1_label, objects.ui_modulation_param1_slider, objects.ui_modulation_param1_value, WHOLE, 0, 4);
    display_front_add_knob(objects.ui_modulation_param2_label, objects.ui_modulation_param2_slider, objects.ui_modulation_param2_value, WHOLE, 1, 4);
    display_front_add_knob(objects.ui_modulation_param3_label, objects.ui_modulation_param3_slider, objects.ui_modulation_param3_value, WHOLE, 2, 4);
    display_front_add_knob(objects.ui_modulation_param4_label, objects.ui_modulation_param4_slider, objects.ui_modulation_param4_value, WHOLE, 3, 4);
    display_front_add_knob_list(objects.ui_modulation_ts_dropdown, 0, 4);
    // some models have no fourth one
    display_front_spread_knobs(4, objects.ui_modulation_ts_dropdown);
    display_front_add_enable(objects.ui_modulation_enable_label, objects.ui_modulation_enable_switch);
    display_toggle_add_buttons(objects.ui_modulation_mode_label, objects.ui_modulation_model_dropdown, &(tButtonsLook){Models, NULL, 0, ROW_LEFT, MOD_BUTTONS_WIDTH});
    display_toggle_add(objects.ui_modulation_sync_label, objects.ui_modulation_sync_switch, &(tToggleLook){"Sync", "Off", "On", MOD_SYNC_LEFT, SWITCH_WIDTH});
    add_position(objects.ui_modulation_post_label, objects.ui_modulation_post_switch, POSITION_LEFT);
}

static void create_delay(void)
{
    display_front_create(objects.ui_delay_tab, FINISH_DELAY, true);
    display_front_add_knob(objects.ui_delay_ts_label, objects.ui_delay_ts_slider, objects.ui_delay_ts_value, WHOLE, 0, 3);
    display_front_add_knob(objects.ui_delay_feedback_label, objects.ui_delay_feedback_slider, objects.ui_delay_feedback_value, WHOLE, 1, 3);
    display_front_add_knob(objects.ui_delay_mix_label, objects.ui_delay_mix_slider, objects.ui_delay_mix_value, WHOLE, 2, 3);
    display_front_add_knob_list(objects.ui_delay_ts_dropdown, 0, 3);
    display_front_add_enable(objects.ui_delay_enable_label, objects.ui_delay_enable_switch);
    display_toggle_add(objects.ui_delay_mode_label, objects.ui_delay_model_dropdown, &(tToggleLook){"Model", "Digital", "Tape", ROW_LEFT, DELAY_MODEL_WIDTH});
    display_toggle_add(objects.ui_delay_sync_label, objects.ui_delay_sync_switch, &(tToggleLook){"Sync", "Off", "On", DELAY_SYNC_LEFT, DELAY_SWITCH_WIDTH});
    display_toggle_add(objects.ui_delay_ping_pong_label, objects.ui_delay_ping_pong_switch, &(tToggleLook){"Ping Pong", "Off", "On", DELAY_PING_PONG_LEFT, DELAY_SWITCH_WIDTH});
    add_position(objects.ui_delay_post_label, objects.ui_delay_post_switch, DELAY_POSITION_LEFT);
    display_echo_create(ECHO_DELAY, DELAY_GRAPH_LEFT, DELAY_GRAPH_WIDTH);
}

static void create_reverb(void)
{
    static const char* const Models[] = {"1", "2", "3", "4", "Room", "Plate"};

    display_front_create(objects.ui_reverb_tab, FINISH_REVERB, true);
    display_front_add_knob(objects.ui_reverb_mix_label, objects.ui_reverb_mix_slider, objects.ui_reverb_mix_value, WHOLE, 0, 4);
    display_front_add_knob(objects.ui_reverb_time_label, objects.ui_reverb_time_slider, objects.ui_reverb_time_value, WHOLE, 1, 4);
    display_front_add_knob(objects.ui_reverb_predelay_label, objects.ui_reverb_predelay_slider, objects.ui_reverb_predelay_value, WHOLE, 2, 4);
    display_front_add_knob(objects.ui_reverb_color_label, objects.ui_reverb_color_slider, objects.ui_reverb_color_value, WHOLE, 3, 4);
    display_front_add_enable(objects.ui_reverb_enable_label, objects.ui_reverb_enable_switch);
    display_toggle_add_buttons(objects.ui_reverb_mode_label, objects.ui_reverb_model_dropdown, &(tButtonsLook){Models, "Spring", 4, ROW_LEFT, REVERB_BUTTONS_WIDTH});
    // always behind the amplifier
    display_toggle_add(objects.ui_reverb_post_label, objects.ui_reverb_post_switch, &(tToggleLook){"Position", "Post", "Last", POSITION_LEFT, SWITCH_WIDTH});
    display_echo_create(ECHO_REVERB, REVERB_GRAPH_LEFT, REVERB_GRAPH_WIDTH);
}

static void create_global(void)
{
    display_front_create(objects.ui_global_tab, FINISH_GLOBAL, false);
    display_front_add_knob(objects.ui_bpm_label, objects.ui_bpm_slider, objects.ui_bpm_value, WHOLE, 0, 4);
    display_front_add_knob(objects.ui_input_trim_label, objects.ui_input_trim_slider, objects.ui_input_trim_value, WHOLE, 1, 4);
    display_front_add_knob(objects.ui_tuning_reference_label, objects.ui_tuning_reference_slider, objects.ui_tuning_reference_value, WHOLE, 2, 4);
    display_front_add_knob(objects.ui_volume_label, objects.ui_volume_slider, objects.ui_volume_value, WHOLE, 3, 4);
    display_toggle_add(objects.ui_cab_bypass_label, objects.ui_cab_bypass_switch, &(tToggleLook){"Cab Bypass", "Off", "On", WIDE_SWITCH_LEFT, WIDE_SWITCH_WIDTH});
    display_toggle_add(objects.ui_direct_monitor_label, objects.ui_direct_monitor_switch, &(tToggleLook){"Dir Monitor", "Off", "On", WIDE_SWITCH_LEFT + WIDE_SWITCH_STEP, WIDE_SWITCH_WIDTH});
    display_toggle_add(objects.ui_tempo_sourcet_label, objects.ui_tempo_source_switch, &(tToggleLook){"Tempo", "Global", "Preset", WIDE_SWITCH_LEFT + 2 * WIDE_SWITCH_STEP, WIDE_SWITCH_WIDTH});
}

void display_knobs_init(void)
{
    display_skin_init();
    display_skin_tile(objects.settings, &ui_img_leather);
    lv_obj_set_pos(objects.ui_settings_tab_view, 0, 0);
    lv_obj_set_size(objects.ui_settings_tab_view, LV_HOR_RES, TAB_VIEW_HEIGHT);
    lv_obj_set_style_outline_width(objects.ui_settings_tab_view, 0, LV_PART_MAIN);
    display_chain_create(objects.ui_settings_tab_view);

    create_gate();
    create_compressor();
    create_amplifier();
    create_eq();
    create_modulation();
    create_delay();
    create_reverb();
    create_global();

    lv_timer_create(refresh, REFRESH_PERIOD_MS, NULL);
}
