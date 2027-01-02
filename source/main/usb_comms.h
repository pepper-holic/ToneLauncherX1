/*
 Copyright (C) 2024  Greg Smith

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

 Modified in 2026 for an unofficial version, see NOTICE
*/


#ifndef _USB_COMMS_H
#define _USB_COMMS_H

#include "usb/usb_host.h"
#include "midi_feedback.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IK_MULTIMEDIA_USB_VENDOR        0x1963
#define TONEX_ONE_PRODUCT_ID            0x00D1


// Amp Modeller types
enum AmpModellers
{
    AMP_MODELLER_NONE,
    AMP_MODELLER_TONEX_ONE,
};

enum USB_Commands
{
    USB_COMMAND_SET_PRESET,
    USB_COMMAND_MODIFY_PARAMETER,
    USB_COMMAND_LOAD_PRESET_TO_SLOT_A,
    USB_COMMAND_LOAD_PRESET_TO_SLOT_B,
    USB_COMMAND_SAVE_PRESET,
    USB_COMMAND_SET_AB_SLOTS,
    USB_COMMAND_RESTORE_TONE,
    USB_COMMAND_LOAD_SCENE,
    USB_COMMAND_BACKUP_TONES,
    USB_COMMAND_RESTORE_BACKUP,
    USB_COMMAND_ANSWER_TONE_SYNC,
    USB_COMMAND_RESET_EFFECT,
    USB_COMMAND_KEEP_TONE,
    USB_COMMAND_PLAY_SONG,
    USB_COMMAND_COMPARE_TONES,
    USB_COMMAND_PASTE_EFFECT
};

typedef struct 
{
    usb_host_client_handle_t client_hdl;
    uint8_t dev_addr;
    usb_device_handle_t dev_hdl;
    uint32_t actions;
} class_driver_t;

typedef struct 
{
    uint8_t Command;
    uint32_t Payload;
    float PayloadFloat;
} tUSBMessage;

void init_usb_comms(void);

// thread safe public API
void usb_set_preset(uint32_t preset);
void usb_modify_parameter(uint16_t index, float value);
void usb_modify_parameter_from_source(uint16_t index, float value, midi_feedback_source_t source);
void usb_load_preset_to_slot_a(uint32_t preset);
void usb_load_preset_to_slot_b(uint32_t preset);
void usb_set_ab_slots(uint32_t preset_a, uint32_t preset_b);
void usb_save_preset(void);
uint8_t usb_get_max_presets_for_connected_modeller(void);
uint8_t usb_get_first_preset_index_for_connected_modeller(void);
uint8_t usb_get_connected_modeller_type(void);
void usb_request_tone_restore(void);
void usb_request_tone_backup(void);          // Tonex One only, see tone_backup.h
void usb_request_backup_restore(void);       // only the active preset
void usb_request_effect_reset(uint8_t effect);         // tToneEffect of the active preset, see tone_origin.h
void usb_request_keep_tone(void);                       // a reset brings the current tone back from now on
void usb_answer_tone_sync(uint16_t preset, uint8_t answer);     // see tone_sync.h
void usb_request_scene(uint16_t preset, uint8_t scene);        // Tonex One only, see tone_scenes.h
// As soon as the tone of the preset is here, which has to be selected before. The scene counts from 1, 0 leaves it or the tempo
void usb_request_song(uint16_t preset, uint8_t scene, uint8_t bpm, uint8_t boost);
void usb_request_compare(void);                                 // see tone_snapshot.h
void usb_request_paste(uint8_t effect);                         // see effect_clipboard.h

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
