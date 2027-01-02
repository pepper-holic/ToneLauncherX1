/*
 Stands in for control.c, usb_comms.c and the UI actions of display.c.
 No pedal, storage or restart: requests only change what the simulator shows.
*/
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_app_desc.h"
#include "lvgl.h"
#include "screens.h"
#include "actions.h"
#include "usb_comms.h"
#include "control.h"
#include "tonex_params.h"
#include "preset_favorites.h"
#include "setlist.h"
#include "display.h"
#include "display_dialog.h"
#include "tone_backup.h"
#include "tone_memory.h"
#include "tone_scenes.h"
#include "tone_snapshot.h"
#include "event_log.h"
#include "solo_boost.h"
#include "fake_controller.h"
#include "skin_choice.h"

#define PRESET_COUNT    20

const esp_app_desc_t* esp_app_get_description(void)
{
    static const esp_app_desc_t app = {APP_VERSION};

    return &app;
}

static const char* const PRESET_NAMES[PRESET_COUNT] = {
    "Clean Twin", "Edge of Breakup", "Midnight Drive Crunch", "British Lead", "Sunday Morning Warm Clean",
    "Modern Heavy", "Bright Chime", "Tweed Blues", "Caf\xC3\xA9 Clean", "Smooth Lead",
    "Tight Rhythm", "Wide Modern", "Slow Doom", "Bass DI", "Bass Grit",
    "Acoustic Sim", "Fuzz Wall", "Ambient Clean", "Solo Boost", "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW"
};

static uint8_t preset_order[MAX_SUPPORTED_PRESETS];
static uint8_t current_order_index = 2;
static uint32_t last_reset_groups;
static void show_effect_values(void);
static uint32_t tone_restores;
static int32_t last_sent_value = -1;
static uint32_t sent_values;
static bool favorites[PRESET_COUNT];

static void show_preset(void)
{
    char name[MAX_PRESET_NAME_LENGTH];
    control_get_preset_name(preset_order[current_order_index], name);
    lv_label_set_text_fmt(objects.ui_preset_heading_label, "%d: %s", current_order_index + 1, name);
}

void fake_controller_init(void)
{
    tone_scenes_load();
    setlist_load();
    tone_backup_load();
    tone_memory_load();
    for (int i = 0; i < MAX_SUPPORTED_PRESETS; i++)
    {
        preset_order[i] = (uint8_t)i;
    }
    show_preset();

    // as display_tonex.c does it: tenths
    lv_obj_t* const sliders[] = {objects.ui_amplifier_gain_slider, objects.ui_amplifier_volume_slider, objects.ui_amplifier_presense_slider,
        objects.ui_amplifier_depth_slider, objects.ui_eq_bass_slider, objects.ui_eq_mid_slider, objects.ui_eq_treble_slider};
    for (int i = 0; i < sizeof(sliders) / sizeof(sliders[0]); i++)
    {
        lv_slider_set_range(sliders[i], 0, 100);
        lv_slider_set_value(sliders[i], 50, LV_ANIM_OFF);
    }
    lv_slider_set_range(objects.ui_eq_mid_qslider, 2, 30);
    lv_slider_set_value(objects.ui_eq_mid_qslider, 7, LV_ANIM_OFF);
    show_effect_values();
    fake_controller_show_skin(0);
}

uint32_t fake_controller_last_reset_groups(void) { return last_reset_groups; }
uint32_t fake_controller_tone_restores(void) { return tone_restores; }
int32_t fake_controller_last_sent_value(void) { return last_sent_value; }
uint32_t fake_controller_sent_values(void) { return sent_values; }

// control.c
uint8_t* control_get_preset_order(void) { return preset_order; }
uint32_t control_get_current_preset_order_index(void) { return current_order_index; }
uint32_t control_get_current_preset_index(void) { return preset_order[current_order_index]; }
void control_request_save_favorites(void) {}
void control_request_save_setlist(void) { setlist_save(); }
void control_request_save_tone_memory(uint16_t preset) { tone_memory_save(preset); }
void control_request_save_boost(void) { solo_boost_save(); }
void control_request_save_event_log(void) { event_log_save(); }
void control_save_user_data(uint8_t reboot) {}
static uint32_t tone_sync;
static uint32_t saved_clock = LCD_PANEL_CONFIG_PIXEL_CLOCK_DEFAULT;
static uint32_t lcd_clock = LCD_PANEL_CONFIG_PIXEL_CLOCK_DEFAULT;
static int32_t reset_effect = -1;
uint32_t control_get_config_item_int(uint32_t item)
{
    return (item == CONFIG_ITEM_TONE_SYNC) ? tone_sync : (item == CONFIG_ITEM_INT_LCD_PANEL_PIXEL_CLOCK) ? saved_clock : 0;
}
void control_set_config_item_int(uint32_t item, uint32_t value)
{
    tone_sync = (item == CONFIG_ITEM_TONE_SYNC) ? value : tone_sync;
    saved_clock = (item == CONFIG_ITEM_INT_LCD_PANEL_PIXEL_CLOCK) ? value : saved_clock;
}
void platform_set_pixel_clock(uint32_t pixel_clock) { lcd_clock = pixel_clock; }
uint32_t fake_controller_lcd_clock(void) { return lcd_clock; }
void usb_request_effect_reset(uint8_t effect) { reset_effect = effect; }
int32_t fake_controller_reset_effect(void) { return reset_effect; }
static uint32_t kept_tones;
void usb_request_keep_tone(void) { kept_tones++; }
uint32_t fake_controller_kept_tones(void) { return kept_tones; }

static int32_t tone_answer = -1;
int32_t fake_controller_tone_answer(void) { return tone_answer; }
void usb_answer_tone_sync(uint16_t preset, uint8_t answer)
{
    printf("answer %d for preset %d\n", answer, preset);
    tone_answer = answer;
    tone_memory_stop_asking();
}

static void select_preset(uint8_t preset)
{
    for (uint8_t index = 0; index < PRESET_COUNT; index++)
    {
        if (preset_order[index] == preset)
        {
            control_request_preset_index(index);
        }
    }
}

static void play_song(void)
{
    tSetlistSong song;

    if (setlist_get_song((uint8_t)setlist_get_position(), &song) && (song.scene > 0))
    {
        usb_request_scene(song.preset, song.scene - 1);
    }
    if (song.bpm > 0)
    {
        usb_modify_parameter(TONEX_GLOBAL_BPM, song.bpm);
    }
    if (song.boost != SONG_BOOST_KEEP)
    {
        solo_boost_set(song.boost == SONG_BOOST_ON);
    }
}

static void step_preset(bool is_forward)
{
    uint8_t preset;

    if (!setlist_is_started())
    {
        control_request_preset_index((current_order_index + (is_forward ? 1 : PRESET_COUNT - 1)) % PRESET_COUNT);
    }
    else if (setlist_step(is_forward, false, &preset))
    {
        select_preset(preset);
        play_song();
    }
}

void control_request_preset_up(void) { step_preset(true); }
void control_request_preset_down(void) { step_preset(false); }

void control_request_setlist_start(void)
{
    uint8_t preset;

    if (setlist_start((uint8_t)control_get_current_preset_index(), &preset))
    {
        select_preset(preset);
    }
}

void control_request_language(tLanguage language)
{
    printf("language %d (restart on the real board)\n", (int)language);
    ui_language_save(language);
}

// preset_favorites.c
bool preset_favorites_is_set(uint8_t preset) { return preset < PRESET_COUNT && favorites[preset]; }
void preset_favorites_set(uint8_t preset, bool is_favorite) { if (preset < PRESET_COUNT) favorites[preset] = is_favorite; }

void control_get_preset_name(uint8_t preset, char* dest)
{
    snprintf(dest, MAX_PRESET_NAME_LENGTH, "%s", preset < PRESET_COUNT ? PRESET_NAMES[preset] : "");
}

void control_request_preset_index(uint8_t index)
{
    printf("preset -> %d\n", index + 1);
    current_order_index = index;
    show_preset();
}

void control_request_config_reset(uint32_t groups)
{
    printf("reset groups 0x%02X (restart on the real board)\n", (unsigned)groups);
    last_reset_groups = groups;
}

// tonex_params.c. Only the parameters that are read directly have a value here
#define FAKE_RATE_PARAM         1
static tModellerParameter fake_params[TONEX_GLOBAL_LAST] = {
    [TONEX_PARAM_EQ_BASS] = {5, 0, 10, "EQ BASS"},
    [TONEX_PARAM_EQ_MID] = {5, 0, 10, "EQ MID"},
    [TONEX_PARAM_EQ_MIDQ] = {0.7f, 0.2f, 3.0f, "EQ MIDQ"},
    [TONEX_PARAM_EQ_TREBLE] = {5, 0, 10, "EQ TREBLE"},
    [TONEX_PARAM_EQ_BASS_FREQ] = {300, 75, 600, "EQ BFREQ"},
    [TONEX_PARAM_EQ_MID_FREQ] = {750, 150, 5000, "EQ MIDFREQ"},
    [TONEX_PARAM_EQ_TREBLE_FREQ] = {1900, 1000, 4000, "EQ TFREQ"},
    [TONEX_PARAM_VIR_MIC_1_X] = {2, 0, 10},
    [TONEX_PARAM_VIR_MIC_1_Z] = {1, 0, 10},
    [TONEX_PARAM_VIR_MIC_2] = {2, 0, 2},
    [TONEX_PARAM_VIR_MIC_2_X] = {7, 0, 10},
    [TONEX_PARAM_VIR_MIC_2_Z] = {5, 0, 10},
    [TONEX_PARAM_VIR_BLEND] = {0, -100, 100},
    [TONEX_GLOBAL_MASTER_VOLUME] = {-6, -40, 3},
};
static float last_modified_value;
static uint32_t wrong_values;

uint32_t fake_controller_wrong_values(void) { return wrong_values; }

void fake_controller_change_values(void)
{
    for (int index = 0; index < TONEX_GLOBAL_LAST; index++)
    {
        if (fake_params[index].Max > fake_params[index].Min)
        {
            fake_params[index].Value = fake_params[index].Min + (fake_params[index].Max - fake_params[index].Min) * (rand() % 101) / 100;
        }
    }
    show_effect_values();
}

void control_request_save_scenes(uint16_t preset)
{
    printf("save scenes of preset %d\n", preset);
    tone_scenes_save(preset);
}

// display.c
void UI_ShowToast(char* text)
{
    display_toast(text);
}

esp_err_t tonex_params_get_locked_access(tModellerParameter** params) { *params = fake_params; return ESP_OK; }
esp_err_t tonex_params_release_locked_access(void) { return ESP_OK; }
float fake_controller_param(uint16_t index) { return fake_params[index].Value; }
float fake_controller_last_modified_value(void) { return last_modified_value; }

static void set_value(lv_obj_t* slider, lv_obj_t* label, int32_t min, int32_t max, int32_t value, const char* text)
{
    lv_slider_set_range(slider, min, max);
    lv_slider_set_value(slider, value, LV_ANIM_OFF);
    lv_label_set_text(label, text);
}

static void show_effect_values(void)
{
    set_value(objects.ui_noise_gate_threshold_slider, objects.ui_noise_gate_threshold_value, -100, 0, -64, "-64 dB");
    set_value(objects.ui_noise_gate_release_slider, objects.ui_noise_gate_release_value, 5, 500, 60, "60 ms");
    set_value(objects.ui_noise_gate_depth_slider, objects.ui_noise_gate_depth_value, -100, -20, -60, "-60 dB");
    set_value(objects.ui_modulation_param1_slider, objects.ui_modulation_param1_value, 0, 10, 1, "1.3 Hz");
    set_value(objects.ui_modulation_param2_slider, objects.ui_modulation_param2_value, 0, 100, 40, "40%");
    set_value(objects.ui_modulation_param3_slider, objects.ui_modulation_param3_value, 0, 10, 5, "5.0");
    set_value(objects.ui_delay_ts_slider, objects.ui_delay_ts_value, 0, 1000, 380, "380 ms");
    set_value(objects.ui_volume_slider, objects.ui_volume_value, -40, 3, 0, "0.0 dB");
    lv_label_set_text(objects.ui_modulation_param1_label, "Rate");
    lv_label_set_text(objects.ui_modulation_param2_label, "Depth");
    lv_label_set_text(objects.ui_modulation_param3_label, "Level");
    lv_obj_add_flag(objects.ui_modulation_param4_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.ui_modulation_param4_slider, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.ui_modulation_param4_value, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_user_data(objects.ui_modulation_param1_value, (void*)(uintptr_t)FAKE_RATE_PARAM);
    fake_params[FAKE_RATE_PARAM].Value = 1.3f;
}

// usb_comms.c
void usb_modify_parameter(uint16_t index, float value)
{
    printf("parameter %d -> %.2f\n", (int)index, value);
    last_modified_value = value;
    if (index >= TONEX_GLOBAL_LAST)
    {
        wrong_values++;
        return;
    }
    if (!isfinite(value) || ((fake_params[index].Max > fake_params[index].Min) && ((value < fake_params[index].Min) || (value > fake_params[index].Max))))
    {
        printf("parameter %d has the wrong value %f\n", (int)index, value);
        wrong_values++;
    }
    fake_params[index].Value = value;
}

uint8_t usb_get_connected_modeller_type(void) { return AMP_MODELLER_TONEX_ONE; }
uint8_t usb_get_max_presets_for_connected_modeller(void) { return PRESET_COUNT; }
uint8_t usb_get_first_preset_index_for_connected_modeller(void) { return 1; }

static bool is_loading;
void fake_controller_set_loading(bool is_on) { is_loading = is_on; }
bool tone_snapshot_is_restoring(void) { return is_loading; }
bool tone_snapshot_is_loaded(uint16_t preset) { return true; }

void usb_request_scene(uint16_t preset, uint8_t scene)
{
    static float values[TONEX_PARAM_LAST];

    if (tone_scenes_get(preset, scene, values))
    {
        tone_scenes_use(preset, scene);
        for (int index = 0; index < TONEX_PARAM_LAST; index++)
        {
            fake_params[index].Value = values[index];
        }
    }
}

static tCompareSide compare_side;
static int32_t pasted_effect = -1;
tCompareSide tone_snapshot_get_compare_side(void) { return compare_side; }
void usb_request_compare(void) { compare_side = (compare_side == COMPARE_A) ? COMPARE_B : COMPARE_A; }
void usb_request_paste(uint8_t effect) { pasted_effect = effect; }
int32_t fake_controller_pasted_effect(void) { return pasted_effect; }

static uint32_t backup_requests;
static uint32_t tempo_taps;
uint32_t fake_controller_backup_requests(void) { return backup_requests; }
uint32_t fake_controller_tempo_taps(void) { return tempo_taps; }
void usb_request_tone_backup(void) { backup_requests++; }
void usb_request_backup_restore(void) { printf("restore backup\n"); }
void control_trigger_tap_tempo(void) { tempo_taps++; }
static uint8_t shown_skin;
uint8_t control_get_current_skin(void) { return shown_skin; }

void control_request_skin(uint8_t skin)
{
    shown_skin = (skin == SKIN_AUTOMATIC) ? 0 : skin;
    fake_controller_show_skin(shown_skin);
}

void usb_request_tone_restore(void)
{
    printf("restore tone\n");
    tone_restores++;
}

// display.c actions
void action_gesture(lv_event_t* e)
{
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());

    if (dir == LV_DIR_LEFT && current_order_index < PRESET_COUNT - 1)
    {
        control_request_preset_index(current_order_index + 1);
    }
    else if (dir == LV_DIR_RIGHT && current_order_index > 0)
    {
        control_request_preset_index(current_order_index - 1);
    }
}

void action_show_settings_page(lv_event_t* e) { lv_scr_load_anim(objects.settings, LV_SCR_LOAD_ANIM_FADE_IN, 0, 0, false); }
void action_close_settings_page(lv_event_t* e) { lv_scr_load_anim(objects.screen1, LV_SCR_LOAD_ANIM_FADE_IN, 0, 0, false); }

// not simulated
void action_next_clicked(lv_event_t* e) {}
void action_previous_clicked(lv_event_t* e) {}
void action_enable_skin_edit(lv_event_t* e)
{
    lv_obj_clear_state(objects.ui_preset_details_text_area, LV_STATE_DISABLED);
    lv_keyboard_set_textarea(objects.ui_entry_keyboard, objects.ui_preset_details_text_area);
    lv_obj_clear_flag(objects.ui_entry_keyboard, LV_OBJ_FLAG_HIDDEN);
}
void action_keyboard_ok(lv_event_t* e) {}
void action_preset_description_pressed(lv_event_t* e) {}
static uint32_t value_entry_requests;
uint32_t fake_controller_value_entries(void) { return value_entry_requests; }
void action_value_clicked(lv_event_t* e)
{
    value_entry_requests++;
    char text[24];
    snprintf(text, sizeof(text), "%g", atof(lv_label_get_text(lv_event_get_target(e))));
    lv_textarea_set_text(objects.ui_settings_text_entry, text);
    lv_obj_clear_flag(objects.ui_settings_dialog, LV_OBJ_FLAG_HIDDEN);
}
void action_value_keyboard_ok(lv_event_t* e)
{
    lv_obj_add_flag(objects.ui_settings_dialog, LV_OBJ_FLAG_HIDDEN);
}

// the switches are not simulated
void action_parameter_changed(lv_event_t* e)
{
    lv_obj_t* obj = lv_event_get_current_target(e);

    if (lv_obj_check_type(obj, &lv_slider_class))
    {
        last_sent_value = lv_slider_get_value(obj);
        sent_values++;
        printf("slider -> %d\n", (int)last_sent_value);
    }
}
