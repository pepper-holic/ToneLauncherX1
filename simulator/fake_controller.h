#pragma once
#include <stdbool.h>
#include <stdint.h>

void fake_controller_init(void);
uint32_t fake_controller_value_entries(void);
uint32_t fake_controller_last_reset_groups(void);
uint32_t fake_controller_tone_restores(void);
uint32_t fake_controller_lcd_clock(void);
uint32_t fake_controller_kept_tones(void);
int32_t fake_controller_reset_effect(void);
int32_t fake_controller_pasted_effect(void);     // -1 before the first
// value of a slider that was sent last, and how many were sent
int32_t fake_controller_last_sent_value(void);
uint32_t fake_controller_sent_values(void);
float fake_controller_last_modified_value(void);
float fake_controller_param(uint16_t index);

// puts a picture of skins.bin on the main screen. False if it has the wrong format
bool fake_controller_show_skin(uint32_t skin);
uint32_t fake_controller_backup_requests(void);
uint32_t fake_controller_tempo_taps(void);
int32_t fake_controller_tone_answer(void);      // to the last question, see tToneAnswer. -1 before

// how many values were not in the range of the pedal
void fake_controller_set_loading(bool is_on);
uint32_t fake_controller_wrong_values(void);
// as if the knobs of the pedal were turned
void fake_controller_change_values(void);
