/*
 Copyright (C) 2025  Greg Smith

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


#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_check.h"
#include "esp_log.h"
#include "usb/usb_host.h"
#include "nvs_flash.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "esp_ota_ops.h"
#include "sys/param.h"
#include "main.h"
#include "control.h"
#include "usb_comms.h"
#include "usb/usb_host.h"
#include "usb_tonex_one.h"
#include "tonex_params.h"
#include "tone_scenes.h"
#include "display_korean.h"
#include "midi_helper.h"
#include "midi_parser.h"
#include "midi_feedback.h"
#include "midi_helper_tonex.h"
#include "display.h"
#include "display_performance.h"
#include "footswitches.h"
#include "solo_boost.h"
#include "midi_actions.h"

// for the scenes and the solo boost, see MidiCommands.md
#define MIDI_SOLO_CC            96
#define MIDI_SCENE_CC           97          // 105 belongs to the MIDI footswitch
#define MIDI_SOLO_ON            64

static const char *TAG = "app_midi_helper";
#define MIDI_FOOTSWITCH_CC 105

typedef struct
{
    uint8_t channel;
    bool enable_CC;
    midi_feedback_source_t source;
} tMidiInput;

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
float midi_helper_scale_midi_to_float(uint16_t param_index, uint8_t midi_value)
{
    //Alteração realizada para não usar mais a função tonex_params_get_min_max.
    //A função agora irá retornar valores convertidos de acordo com a medida do campo.
    //By: Wilson Baião 05/11/2026
    
    // float min;
    // float max;

    // // scale 0..127 midi value to param
    // return min + (((float)midi_value / 127.0f) * (max - min));
    float min = 0.0f;
    float max = 0.0f;
    esp_err_t err;

    // // get this params min/max values
    // tonex_params_get_min_max(param_index, &min, &max);
 
    err = tonex_params_get_min_max(param_index, &min, &max);
 
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "Unable to get parameter %u range for MIDI scaling", (unsigned)param_index);
        return 0.0f;
    }
 
    // scale 0..127 midi value to param
    return min + (((float)midi_value / 127.0f) * (max - min));

}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
float midi_helper_boolean_midi_to_float(uint8_t midi_value)
{
    if (midi_value == MIDI_BOOL_ENABLE)
    {
        return 1.0f;
    }
    else
    {
        return 0.0f;
    }
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
esp_err_t midi_helper_adjust_param_via_midi(uint8_t change_num, uint8_t midi_value, midi_feedback_source_t source)
{
    switch (usb_get_connected_modeller_type())
    {
        case AMP_MODELLER_TONEX_ONE:
        {
            if (change_num == MIDI_SCENE_CC)
            {
                if (!tone_scenes_is_saved(control_get_current_preset_index(), midi_value))
                {
                    UI_ShowToast((char*)ui_text("Nothing saved here yet"));
                    return ESP_OK;
                }
                usb_request_scene(control_get_current_preset_index(), midi_value);
                return ESP_OK;
            }
            if (change_num == MIDI_SOLO_CC)
            {
                return solo_boost_set(midi_value >= MIDI_SOLO_ON) ? ESP_OK : ESP_FAIL;
            }
            return midi_helper_tonex_adjust_param_via_midi(change_num, midi_value, source);
        } break;

        default:
        {
            return midi_helper_tonex_adjust_param_via_midi(change_num, midi_value, source);
        } break;
    }
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
uint16_t midi_helper_get_param_for_change_num(uint8_t change_num, uint8_t midi_value_1, uint8_t midi_value_2)
{
    return midi_helper_tonex_get_param_for_change_num(change_num, midi_value_1, midi_value_2);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static void midi_helper_on_program(uint8_t channel, uint8_t program, void* arg)
{
    const tMidiInput* input = arg;

    if (channel == input->channel)
    {
        uint8_t target = control_get_pc_map()[program];
        uint8_t control;
        uint8_t value;

        if ((input->source == MIDI_FEEDBACK_SOURCE_BLE_CENTRAL) && display_performance_is_open())
        {
            target = midi_action_on_stage(program, target);
        }
        if (!midi_action_is_valid(target))
        {
            control_request_preset_index(target);
        }
        else if (midi_action_get(target, solo_boost_is_on(), &control, &value))
        {
            midi_helper_adjust_param_via_midi(control, value, input->source);
        }
    }
}

static void midi_helper_on_control(uint8_t channel, uint8_t number, uint8_t value, void* arg)
{
    const tMidiInput* input = arg;

    if ((input->source == MIDI_FEEDBACK_SOURCE_BLE_CENTRAL) && display_performance_is_open())
    {
        uint8_t action = midi_action_of_bank_change(number, value);

        if (midi_action_get(action, false, &number, &value))
        {
            midi_helper_adjust_param_via_midi(number, value, input->source);
            return;
        }
    }
    if (!input->enable_CC || (channel != input->channel))
    {
        return;
    }
    if (number == MIDI_FOOTSWITCH_CC)
    {
        footswitch_handle_midi_cc(value, input->source);
    }
    else
    {
        midi_helper_adjust_param_via_midi(number, value, input->source);
    }
}

void midi_helper_process_incoming_data(const uint8_t* data, uint16_t length, uint8_t midi_channel, uint8_t enable_CC, midi_feedback_source_t source)
{
    static tMidiParser wired_parser;
    tMidiInput input = {.channel = midi_channel, .enable_CC = enable_CC != 0, .source = source};
    const tMidiHandlers handlers = {.on_program = midi_helper_on_program, .on_control = midi_helper_on_control, .arg = &input};

    if (source == MIDI_FEEDBACK_SOURCE_WIRED)
    {
        midi_parser_feed(&wired_parser, data, length, &handlers);
    }
    else
    {
        midi_parser_feed_packet(data, length, &handlers);
    }
}
