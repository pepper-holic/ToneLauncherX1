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

//***** Tonex One device *****
//-----------------------------
//idVendor = 0x1963
//idProduct = 0x00D1

//Index  LANGID  String
//0x00   0x0000  0x0409 
//0x01   0x0409  "IK Multimedia"
//0x02   0x0409  "ToneX One"
//0x04   0x0409  "ToneX One Record"
//0x05   0x0409  "ToneX One Playback"
//0x06   0x0409  "ToneX Control VCOM"
//0x09   0x0409  "ToneX One USB Input"
//0x0A   0x0409  "ToneX One USB Output"
//0x0B   0x0409  "ToneX One Internal Clock"
//0x0C   0x0409  "ToneX One In 1"
//0x0D   0x0409  "ToneX One In 2"
//0x10   0x0409  "ToneX One Out 1"
//0x11   0x0409  "ToneX One Out 2"
//0x12   0x0409  "xxxxxxxxxxxxxxxxxxxx"     // Serial Number

//Composite Device.
//- 5 interfaces total
//- Communications Device Class "Tonex Control VCOM"
//- Audio Device Class "Audio Protocol IP version 2.00"

//----------------------------------------------------
//Endpoint 7 is the Control endpoint, using CDC protocol.

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/ringbuf.h"
#include "esp_log.h"
#include "usb/usb_host.h"
#include "usb/cdc_acm_host.h"
#include "driver/i2c_master.h"
#include "usb_comms.h"
#include "usb_commands.h"
#include "usb_tonex_common.h"
#include "usb_tonex_one.h"
#include "control.h"
#include "display.h"
#include "wifi_config.h"
#include "tonex_params.h"
#include "midi_feedback.h"
#include "message_reassembler.h"
#include "utf8_text.h"
#include "tone_backup.h"
#include "tone_snapshot.h"
#include "tone_memory.h"
#include "tone_sync.h"
#include "setlist.h"
#include "solo_boost.h"
#include "display_korean.h"

static const char *TAG = "app_TonexOne";

// preset name is proceeded by this byte sequence:
static const uint8_t ToneOnePresetByteMarker[] = {0xB9, 0x04, 0xB9, 0x02, 0xBC, 0x21};

#define OPEN_ATTEMPTS                               5
#define OPEN_RETRY_MS                               500

// lengths of preset name and drive character
#define TONEX_ONE_RESP_OFFSET_PRESET_NAME_LEN       33      // the last byte of the marker above
#define SYNC_TIMEOUT_MS                             5000
#define CHANGE_TIMEOUT_MS                           1500        // the pedal answers a preset change much sooner
#define CHANGE_ATTEMPTS                             3
#define TONEX_ONE_CDC_INTERFACE_INDEX               0
#define PARAM_CHANGED_LENGTH                        10          // start marker, index, 0x88 and a float
#define PRESET_TEMPO_LENGTH                         12          // start marker, 2 times 0x88 and a float
#define FLOAT_LENGTH                                5           // 0x88 and a float

#define MAX_INPUT_BUFFERS                           3

#define MAX_STATE_DATA                              512
#define MIN_STATE_DATA                              128         // colors of all presets, and the fields at the end

// credit to https://github.com/vit3k/tonex_controller for some of the below details and implementation
enum CommsState
{
    COMMS_STATE_IDLE,
    COMMS_STATE_HELLO,
    COMMS_STATE_READY,
    COMMS_STATE_GET_STATE
};

typedef enum Type 
{
    TYPE_UNKNOWN,
    TYPE_STATE_UPDATE,
    TYPE_HELLO,
    TYPE_STATE_PRESET_DETAILS,
    TYPE_STATE_PRESET_DETAILS_FULL,
    TYPE_PARAM_CHANGED
} Type;

typedef enum Slot
{
    A = 0,
    B = 1,
    C = 2
} Slot;


#define TONEX_STATE_OFFSET_START_INPUT_TRIM     15          // 0x000070c1 (-15.0) -> 0x000058c1 (0) -> 0x00007041 (15.0) 
#define TONEX_STATE_OFFSET_START_STOMP_MODE     19          // 0x00 - off, 0x01 - on
#define TONEX_STATE_OFFSET_START_CAB_BYPASS     20          // 0x00 - off, 0x01 - on
#define TONEX_STATE_OFFSET_START_TUNING_MODE    21          // 0x00 - mute, 0x01 - through
#define TONEX_STATE_OFFSET_START_COLORS         22

#define TONEX_STATE_OFFSET_END_BPM              4          
#define TONEX_STATE_OFFSET_END_TEMPO_SOURCE     6           // 00 - GLOBAL, 01 - PRESET 
#define TONEX_STATE_OFFSET_END_DIRECT_MONITOR   7           // 0x00 - off, 0x01 - on 
#define TONEX_STATE_OFFSET_END_TUNING_REF       9           
#define TONEX_STATE_OFFSET_END_CURRENT_SLOT     11           
#define TONEX_STATE_OFFSET_END_BYPASS_MODE      12
#define TONEX_STATE_OFFSET_END_SLOT_C_PRESET    14
#define TONEX_STATE_OFFSET_END_SLOT_B_PRESET    16
#define TONEX_STATE_OFFSET_END_SLOT_A_PRESET    18


typedef struct __attribute__ ((packed)) 
{
    Type type;
    uint16_t size;
    uint16_t unknown;
} tHeader;

typedef struct __attribute__ ((packed)) 
{
    // storage for current pedal state data
    uint8_t StateData[MAX_STATE_DATA]; 
    uint16_t StateDataLength;

    // storage for current preset details data (short version)
    uint8_t PresetData[TONEX_MAX_SHORT_PRESET_DATA];
    uint16_t PresetDataLength;
    uint16_t PresetParameterStartOffset;
} tPedalData;

typedef struct __attribute__ ((packed)) 
{
    tHeader Header;
    uint8_t SlotAPreset;
    uint8_t SlotBPreset;
    uint8_t SlotCPreset;
    Slot CurrentSlot;
    tPedalData PedalData;
} tTonexMessage;

typedef struct __attribute__ ((packed)) 
{
    tTonexMessage Message;
    uint8_t TonexState;
} tTonexData;

typedef struct
{
    uint8_t Data[TONEX_RX_TEMP_BUFFER_SIZE];
    uint16_t Length;
    uint8_t ReadyToRead : 1;
    uint8_t ReadyToWrite : 1;
    uint32_t Sequence;              // arrival order
} tInputBufferEntry;


// a preset that was selected, until the pedal has sent its tone
typedef struct
{
    bool is_waiting;
    bool is_state_received;
    bool is_asked_again;
    uint16_t preset;
    uint32_t since_ms;
    uint8_t attempts;
} tPresetChange;

/*
** Static vars
*/
static tPresetChange preset_change;

// scene, tempo and boost of a song, until its preset is loaded
static struct
{
    bool is_waiting;
    uint16_t preset;
    uint8_t scene;              // from 1
    uint8_t bpm;
    uint8_t boost;              // tSongBoost
} next_song;
static cdc_acm_dev_hdl_t cdc_dev;
static tTonexData* TonexData;
static char preset_name[TONEX_ONE_RESP_OFFSET_PRESET_NAME_LEN + 1];
static uint8_t* TxBuffer;
static uint8_t* FramedBuffer;
static uint8_t boot_init_needed = 0;
static uint8_t boot_global_request = 0;
static uint8_t boot_preset_request = 0;
static bool is_synced = false;
static bool was_connected = false;
static uint32_t last_message_time = 0;
static volatile tInputBufferEntry* InputBuffers;
static uint32_t rx_sequence = 0;
static uint8_t* PartialMessageBuffer;
static tMessageReassembler reassembler;

/*
** Static function prototypes
*/
static TonexStatus usb_tonex_one_parse(uint8_t* message, uint16_t inlength);
static esp_err_t usb_tonex_one_set_active_slot(Slot newSlot);
static esp_err_t usb_tonex_one_set_preset_in_slot(uint16_t preset, Slot newSlot, uint8_t selectSlot, bool can_toggle_bypass);
static esp_err_t usb_tonex_one_set_ab_slots(uint16_t preset_a, uint16_t preset_b);
static uint16_t usb_tonex_one_get_current_active_preset(void);
static uint16_t usb_tonex_one_get_selected_preset(void);
static Slot usb_tonex_one_slot_for_saving_preset(void);


/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_hello(void)
{
    uint16_t outlength;
    
    ESP_LOGI(TAG, "Sending Hello");

    uint8_t request[] = {0xb9, 0x03, 0x00, 0x82, 0x04, 0x00, 0x80, 0x0b, 0x01, 0xb9, 0x02, 0x02, 0x0b};

    // add framing
    outlength = tonex_common_add_framing(request, sizeof(request), FramedBuffer);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, outlength, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_request_state(void)
{
    uint16_t outlength;

    uint8_t request[] = {0xb9, 0x03, 0x00, 0x82, 0x06, 0x00, 0x80, 0x0b, 0x03, 0xb9, 0x02, 0x81, 0x06, 0x03, 0x0b};

    // add framing
    outlength = tonex_common_add_framing(request, sizeof(request), FramedBuffer);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, outlength, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t __attribute__((unused)) usb_tonex_one_request_preset_details(uint8_t preset_index, uint8_t full_details)
{
    uint16_t outlength;

    ESP_LOGI(TAG, "Requesting full preset details for %d", (int)preset_index);

    uint8_t request[] = {0xb9, 0x03, 0x81, 0x00, 0x03, 0x82, 0x06, 0x00, 0x80, 0x0b, 0x03, 0xb9, 0x04, 0x0b, 0x01, 0x00,  0x00};  

    request[15] = preset_index;
    request[16] = full_details;     // 0x00 = approx 2k byte summary. 0x01 = approx 30k byte full preset details

    // add framing
    outlength = tonex_common_add_framing(request, sizeof(request), FramedBuffer);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, outlength, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_send_single_parameter(uint16_t index, float value)
{
    uint16_t framed_length;

    // NOTE: only supported in newer Pedal firmware that came with Editor support!

    // Build message                                         len LSB  len MSB
    uint8_t message[] = {0xb9, 0x03, 0x81, 0x09, 0x03, 0x82, 0x0A,     0x00, 0x80, 0x0B, 0x03};

    // payload           unknown                 param index             4 byte float value
    uint8_t payload[] = {0xB9, 0x04, 0x02, 0x00, 0x00,         0x88, 0x00, 0x00, 0x00, 0x00 };

    // set param index
    payload[4] = index;

    // set param value
    memcpy((void*)&payload[6], (void*)&value, sizeof(value));

    // build total message
    memcpy((void*)TxBuffer, (void*)message, sizeof(message));
    memcpy((void*)&TxBuffer[sizeof(message)], (void*)payload, sizeof(payload));

    // add framing
    framed_length = tonex_common_add_framing(TxBuffer, sizeof(message) + sizeof(payload), FramedBuffer);

    // debug
    //ESP_LOG_BUFFER_HEXDUMP(TAG, FramedBuffer, framed_length, ESP_LOG_INFO);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, framed_length, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_send_preset_tempo(float value)
{
    uint16_t framed_length;

    // Build message                                         len LSB  len MSB
    uint8_t message[] = {0xb9, 0x03, 0x81, 0x09, 0x03, 0x82, 0x0A,     0x00, 0x80, 0x0B, 0x03};

    // payload           unknown                 param index             4 byte float value
    uint8_t payload[] = {0xB9, 0x04, 0x01, 0x00, 0x01,         0x88, 0x00, 0x00, 0x00, 0x00 };

    // set param value
    memcpy((void*)&payload[6], (void*)&value, sizeof(value));

    // build total message
    memcpy((void*)TxBuffer, (void*)message, sizeof(message));
    memcpy((void*)&TxBuffer[sizeof(message)], (void*)payload, sizeof(payload));

    // add framing
    framed_length = tonex_common_add_framing(TxBuffer, sizeof(message) + sizeof(payload), FramedBuffer);

    // debug
    //ESP_LOG_BUFFER_HEXDUMP(TAG, FramedBuffer, framed_length, ESP_LOG_INFO);

    ESP_LOGI(TAG, "usb_tonex_one_send_preset_tempo");

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, framed_length, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_send_master_volume(float value)
{
    uint16_t framed_length;

    // NOTE: only supported in newer Pedal firmware that came with Editor support!

    // Build message                                         len LSB  len MSB
    uint8_t message[] = {0xb9, 0x03, 0x81, 0x09, 0x03, 0x82, 0x0A,     0x00, 0x80, 0x0B, 0x03};

    // payload           unknown                 param index             4 byte float value
    uint8_t payload[] = {0xB9, 0x04, 0x03, 0x00, 0x00,         0x88, 0x00, 0x00, 0x00, 0x00 };

    // set value
    memcpy((void*)&payload[6], (void*)&value, sizeof(value));

    // build total message
    memcpy((void*)TxBuffer, (void*)message, sizeof(message));
    memcpy((void*)&TxBuffer[sizeof(message)], (void*)payload, sizeof(payload));

    // add framing
    framed_length = tonex_common_add_framing(TxBuffer, sizeof(message) + sizeof(payload), FramedBuffer);

    // debug
    //ESP_LOG_BUFFER_HEXDUMP(TAG, FramedBuffer, framed_length, ESP_LOG_INFO);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, framed_length, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_request_master_volume(void)
{
    uint16_t framed_length;

    // NOTE: only supported in newer Pedal firmware that came with Editor support!

    // Build message                                         len LSB  len MSB
    uint8_t message[] = {0xb9, 0x03, 0x81, 0x0D, 0x03, 0x82, 0x05,     0x00, 0x80, 0x0B, 0x03, 0xB9, 0x03, 0x03, 0x00, 0x00 };

    // build total message
    memcpy((void*)TxBuffer, (void*)message, sizeof(message));

    // add framing
    framed_length = tonex_common_add_framing(TxBuffer, sizeof(message), FramedBuffer);

    // debug
    //ESP_LOG_BUFFER_HEXDUMP(TAG, FramedBuffer, framed_length, ESP_LOG_INFO);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, framed_length, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static void __attribute__((unused)) usb_tonex_one_dump_state(void)
{
    float InputTrim;
    float BPM;
    uint16_t TuningRef;

    memcpy((void*)&BPM, (void*)&TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BPM], sizeof(float));
    memcpy((void*)&InputTrim, (void*)&TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_INPUT_TRIM], sizeof(float));    
    memcpy((void*)&TuningRef, (void*)&TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TUNING_REF], sizeof(uint16_t));

    ESP_LOGI(TAG, "**** Tonex State Data ****");
    ESP_LOGI(TAG, "Input Trim: %3.2f.\t\tStomp Mode: %d", InputTrim, 
                                                          (int)TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_STOMP_MODE]);

    ESP_LOGI(TAG, "Cab Sim Bypass: %d.\t\tTuning Mode: %d", (int)TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_CAB_BYPASS], 
                                                            (int)TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_TUNING_MODE]);

    ESP_LOGI(TAG, "Slot A Preset: %d,\t\tSlot B Preset: %d", (int)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_A_PRESET], 
                                                             (int)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_B_PRESET]);

    ESP_LOGI(TAG, "Slot C Preset: %d.\t\tCurrent Slot: %d", (int)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_C_PRESET], 
                                                            (int)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_CURRENT_SLOT]);

    ESP_LOGI(TAG, "Tuning Reference: %d.\t\tDirect Monitoring: %d", (int)TuningRef, 
                                                                    (int)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_DIRECT_MONITOR]);

    ESP_LOGI(TAG, "BPM: %3.2f\t\t\tTempo Source: %d", BPM, (int)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TEMPO_SOURCE]);     
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t __attribute__((unused)) usb_tonex_one_set_active_slot(Slot newSlot)
{
    uint16_t framed_length;

    ESP_LOGI(TAG, "Setting slot %d", (int)newSlot);

    // Build message, length to 0 for now                    len LSB  len MSB
    uint8_t message[] = {0xb9, 0x03, 0x81, 0x06, 0x03, 0x82, 0,       0,       0x80, 0x0b, 0x03};
    
    // set length 
    message[6] = TonexData->Message.PedalData.StateDataLength & 0xFF;
    message[7] = (TonexData->Message.PedalData.StateDataLength >> 8) & 0xFF;

    // save the slot
    TonexData->Message.CurrentSlot = newSlot;

    // modify the buffer with the new slot
    TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_CURRENT_SLOT] = (uint8_t)newSlot;

    // build total message
    memcpy((void*)TxBuffer, (void*)message, sizeof(message));
    memcpy((void*)&TxBuffer[sizeof(message)], (void*)TonexData->Message.PedalData.StateData, TonexData->Message.PedalData.StateDataLength);

    // add framing
    framed_length = tonex_common_add_framing(TxBuffer, sizeof(message) + TonexData->Message.PedalData.StateDataLength, FramedBuffer);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, framed_length, TONEX_USB_TX_BUFFER_SIZE);    
}


/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_set_preset_in_slot(uint16_t preset, Slot newSlot, uint8_t selectSlot, bool can_toggle_bypass)
{
    uint16_t framed_length;
    
    ESP_LOGI(TAG, "Setting preset %d in slot %d", (int)preset, (int)newSlot);

    // Build message, length to 0 for now                    len LSB  len MSB
    uint8_t message[] = {0xb9, 0x03, 0x81, 0x06, 0x03, 0x82, 0,       0,       0x80, 0x0b, 0x03};
    
    // set length 
    message[6] = TonexData->Message.PedalData.StateDataLength & 0xFF;
    message[7] = (TonexData->Message.PedalData.StateDataLength >> 8) & 0xFF;

    // only loading into a slot leaves the mode of the pedal as it is
    switch (selectSlot ? control_get_config_item_int(CONFIG_ITEM_SAVE_PRESET_TO_SLOT) : SAVE_PRESET_SLOT_CURRENT)
    {
        // force pedal to A/B or Stomp mode. 0 here = A/B mode, 1 = stomp mode
        // thanks to Riccardo for finding
        case SAVE_PRESET_SLOT_A:
        case SAVE_PRESET_SLOT_B:
        {
            TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_STOMP_MODE] = 0;
        } break;

        case SAVE_PRESET_SLOT_C:
        {
            TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_STOMP_MODE] = 1;
        } break;

        case SAVE_PRESET_SLOT_CURRENT:
        {
            // do nothing
        } break;
    }

    // make sure direct monitoring is on so sound not muted from USB connection
    //Removed now, allowing config from UI. TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_DIRECT_MONITOR] = 1;

    // check if setting same preset twice will set bypass
    if (selectSlot && can_toggle_bypass && control_get_config_item_int(CONFIG_ITEM_TOGGLE_BYPASS))
    {
        uint8_t selected_slot = TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_CURRENT_SLOT];

        if ((selected_slot == newSlot) && (preset == usb_tonex_one_get_selected_preset()))
        {
            // are we in bypass mode?
            if (TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BYPASS_MODE] == 1)
            {
                ESP_LOGI(TAG, "Disabling bypass mode");

                // disable bypass mode
                TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BYPASS_MODE] = 0;
            }
            else
            {
                ESP_LOGI(TAG, "Enabling bypass mode");

                // enable bypass mode
                TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BYPASS_MODE] = 1;
            }
        }
        else
        {
            // new preset, disable bypass mode to be sure
            TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BYPASS_MODE] = 0;
        }
    }

    // the slot and the presets in "Message" change when the pedal confirms them
    // set the preset index into the slot position
    switch (newSlot)
    {
        case A:
        {
            TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_A_PRESET] = preset;
        } break;

        case B:
        {
            TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_B_PRESET] = preset;
        } break;

        case C:
        {
            TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_C_PRESET] = preset;
        } break;
    }

    if (selectSlot)
    {
        // modify the buffer with the new slot
        TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_CURRENT_SLOT] = (uint8_t)newSlot;
    }

    // build total message
    memcpy((void*)TxBuffer, (void*)message, sizeof(message));
    memcpy((void*)&TxBuffer[sizeof(message)], (void*)TonexData->Message.PedalData.StateData, TonexData->Message.PedalData.StateDataLength);

    // do framing
    framed_length = tonex_common_add_framing(TxBuffer, sizeof(message) + TonexData->Message.PedalData.StateDataLength, FramedBuffer);

    //ESP_LOGI(TAG, "State Data after changes - framed");
    //ESP_LOG_BUFFER_HEXDUMP(TAG, FramedBuffer, framed_length, ESP_LOG_INFO);

    // send it
    return tonex_common_transmit(cdc_dev, FramedBuffer, framed_length, TONEX_USB_TX_BUFFER_SIZE);
}

/****************************************************************************
* NAME:
* DESCRIPTION:
* PARAMETERS:
* RETURN:
* NOTES:
*****************************************************************************/
static esp_err_t usb_tonex_one_set_ab_slots(uint16_t preset_a, uint16_t preset_b)
{
    uint16_t framed_length;
    uint16_t len = TonexData->Message.PedalData.StateDataLength;

    ESP_LOGI(TAG, "Setting AB slots. A: %d B: %d (Double mode, Slot A active)", (int)preset_a, (int)preset_b);

    // Build message, length to 0 for now                    len LSB  len MSB
    uint8_t message[] = {0xb9, 0x03, 0x81, 0x06, 0x03, 0x82, 0,       0,       0x80, 0x0b, 0x03};

    // set length
    message[6] = len & 0xFF;
    message[7] = (len >> 8) & 0xFF;

    // force A/B (Double) mode (0 = A/B mode, 1 = stomp mode)
    TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_STOMP_MODE] = 0;

    // make sure direct monitoring is on so sound not muted from USB connection
    // removed now, allowing config from UI. TonexData->Message.PedalData.StateData[len - TONEX_STATE_OFFSET_END_DIRECT_MONITOR] = 1;

    // set both slot presets
    TonexData->Message.PedalData.StateData[len - TONEX_STATE_OFFSET_END_SLOT_A_PRESET] = preset_a;
    TonexData->Message.PedalData.StateData[len - TONEX_STATE_OFFSET_END_SLOT_B_PRESET] = preset_b;

    // make Slot A the active slot
    TonexData->Message.PedalData.StateData[len - TONEX_STATE_OFFSET_END_CURRENT_SLOT] = (uint8_t)A;
    TonexData->Message.CurrentSlot = A;

    // update cached slot presets so the active preset reports correctly
    TonexData->Message.SlotAPreset = preset_a;
    TonexData->Message.SlotBPreset = preset_b;

    // build total message
    memcpy((void*)TxBuffer, (void*)message, sizeof(message));
    memcpy((void*)&TxBuffer[sizeof(message)], (void*)TonexData->Message.PedalData.StateData, len);

    // do framing
    framed_length = tonex_common_add_framing(TxBuffer, sizeof(message) + len, FramedBuffer);

    // send it
    if (tonex_common_transmit(cdc_dev, FramedBuffer, framed_length, TONEX_USB_TX_BUFFER_SIZE) != ESP_OK)
    {
        return ESP_FAIL;
    }

    // refresh the display to show Slot A's preset as active
    return usb_tonex_one_request_preset_details(preset_a, 0);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static bool usb_tonex_one_handle_rx(const uint8_t* data, size_t data_len, void* arg)
{
    // debug
    //ESP_LOGI(TAG, "CDC Data received %d", (int)data_len);
    //ESP_LOG_BUFFER_HEXDUMP(TAG, data, data_len, ESP_LOG_INFO);

    if (data_len > TONEX_RX_TEMP_BUFFER_SIZE)
    {
        ESP_LOGE(TAG, "usb_tonex_one_handle_rx data too long! %d", (int)data_len);
        return false;
    }
    else
    {
        // locate a buffer to put it
        for (uint8_t loop = 0; loop < MAX_INPUT_BUFFERS; loop++)
        {
            if (InputBuffers[loop].ReadyToWrite == 1)
            {
                // grab data
                memcpy((void*)InputBuffers[loop].Data, (void*)data, data_len);

                // set buffer as used
                InputBuffers[loop].Length = data_len;
                InputBuffers[loop].Sequence = rx_sequence++;
                InputBuffers[loop].ReadyToWrite = 0;
                InputBuffers[loop].ReadyToRead = 1;      
                
                // debug
                //ESP_LOGI(TAG, "CDC Data buffered into %d", (int)loop);

                return true;
            }
        }
    }

    ESP_LOGE(TAG, "usb_tonex_one_handle_rx no available buffers!");
    return false;
}

// the pedal may not have confirmed it yet
static uint16_t usb_tonex_one_get_selected_preset(void)
{
    return preset_change.is_waiting ? preset_change.preset : usb_tonex_one_get_current_active_preset();
}

static void preset_change_started(uint16_t preset)
{
    preset_change = (tPresetChange){.is_waiting = true, .preset = preset, .since_ms = pdTICKS_TO_MS(xTaskGetTickCount())};
}

static void preset_change_state_received(uint16_t active_preset)
{
    if (!preset_change.is_waiting)
    {
        return;
    }
    if (preset_change.is_asked_again)
    {
        // the change may not have arrived, so the pedal decides
        preset_change.is_asked_again = false;
        preset_change.preset = active_preset;
        usb_tonex_one_request_preset_details(active_preset, 0);
    }
    // when presets change quickly, this can still be the one before
    preset_change.is_state_received = active_preset == preset_change.preset;
}

static void preset_change_details_received(void)
{
    if (preset_change.is_state_received)
    {
        preset_change.is_waiting = false;
    }
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static esp_err_t usb_tonex_one_modify_global(uint16_t global_val, float value)
{
    esp_err_t res = ESP_OK;
    bool needs_state = true;
    float scaled_value;

    switch (global_val)
    {
        case TONEX_GLOBAL_BPM:
        {
            // check if tempo source is global or preset
            if (TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TEMPO_SOURCE] != 0)
            {
                // modify the preset value
                res = usb_tonex_one_send_preset_tempo(value);
            }
            else
            {
                // modify the global BPM value in state packet
                memcpy((void*)&TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BPM], (void*)&value, sizeof(float));
            }
        } break;

        case TONEX_GLOBAL_INPUT_TRIM:
        {
            // modify the input trim value in state
            memcpy((void*)&TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_INPUT_TRIM], (void*)&value, sizeof(float));
            res = ESP_OK;
        } break;

        case TONEX_GLOBAL_CABSIM_BYPASS:
        {
            // modify the cabsim bypass in state
            TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_CAB_BYPASS] = (uint8_t)value;
            res = ESP_OK;
        } break;

        case TONEX_GLOBAL_TEMPO_SOURCE:
        {         
            // modify the tempo source value in state
            TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TEMPO_SOURCE] = (uint8_t)value;
            res = ESP_OK;
        } break;

        case TONEX_GLOBAL_TUNING_REFERENCE:
        {
            // modify the tuning ref value in state packet
            uint16_t freq = (uint16_t)value;
            memcpy((void*)&TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TUNING_REF], (void*)&freq, sizeof(uint16_t));
            res = ESP_OK;
        } break;

        case TONEX_GLOBAL_BYPASS:
        {
            // modify bypass in state
            TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BYPASS_MODE] = (uint8_t)value;
            res = ESP_OK;
        } break;

        case TONEX_GLOBAL_MASTER_VOLUME:
        {                        
            // global volume is sent with a special command
            // Big Tonex uses values -40 to +3, and One uses values from 0 to 10.
            // So, scaling the One's values to match the big Tonex
            scaled_value = ((value + 40.0f) / 43.0f) * 10.0f;

            needs_state = false;
            res = usb_tonex_one_send_master_volume(scaled_value);
            if (res != ESP_OK)
            {
                solo_boost_send_failed();
            }
            else
            {
                // wait a little
                vTaskDelay(20);

                // read value back to update the UI
                res = usb_tonex_one_request_master_volume();
            }
        } break;

        case TONEX_GLOBAL_DIRECT_MONITOR:
        {
            // modify the direct monitor value in state
            TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_DIRECT_MONITOR] = (uint8_t)value;
            res = ESP_OK;
        } break;

        default:
        {
            needs_state = false;
        } break;
    }

    if (needs_state && (res == ESP_OK))
    {
        // this sends the whole state, so a preset that was just selected must stay selected
        res = usb_tonex_one_set_preset_in_slot(usb_tonex_one_get_selected_preset(), usb_tonex_one_slot_for_saving_preset(), 1, false);
    }

    return res;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static TonexStatus usb_tonex_one_parse_state(uint8_t* unframed, uint16_t length, uint16_t index)
{
    tModellerParameter* param_ptr;
    uint16_t data_length = length - index;

    if ((data_length < MIN_STATE_DATA) || (data_length > MAX_STATE_DATA))
    {
        ESP_LOGE(TAG, "State has a wrong length: %d", (int)data_length);
        return STATUS_INVALID_FRAME;
    }

    // it is sent back to the pedal later, so refuse it as a whole
    const uint8_t* state_end = &unframed[length];
    uint8_t slot = *(state_end - TONEX_STATE_OFFSET_END_CURRENT_SLOT);
    uint8_t active_preset = (slot == A) ? *(state_end - TONEX_STATE_OFFSET_END_SLOT_A_PRESET)
                          : ((slot == B) ? *(state_end - TONEX_STATE_OFFSET_END_SLOT_B_PRESET) : *(state_end - TONEX_STATE_OFFSET_END_SLOT_C_PRESET));
    if (active_preset >= MAX_PRESETS_TONEX_ONE)
    {
        ESP_LOGE(TAG, "State has a wrong preset: slot %d, preset %d", (int)slot, (int)active_preset);
        return STATUS_INVALID_FRAME;
    }

    TonexData->Message.Header.type = TYPE_STATE_UPDATE;

    TonexData->Message.PedalData.StateDataLength = data_length;
    memcpy((void*)TonexData->Message.PedalData.StateData, (void*)&unframed[index], TonexData->Message.PedalData.StateDataLength);
    ESP_LOGI(TAG, "Saved Pedal StateData: %d", TonexData->Message.PedalData.StateDataLength);
    
    // save preset details
    TonexData->Message.SlotAPreset = TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_A_PRESET];
    TonexData->Message.SlotBPreset = TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_B_PRESET];
    TonexData->Message.SlotCPreset = TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_SLOT_C_PRESET];
    TonexData->Message.CurrentSlot = TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_CURRENT_SLOT];
 
    // update global params
    if (tonex_params_get_locked_access(&param_ptr) == ESP_OK)
    {
        memcpy((void*)&param_ptr[TONEX_GLOBAL_INPUT_TRIM].Value, (void*)&TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_INPUT_TRIM], sizeof(float));
        param_ptr[TONEX_GLOBAL_CABSIM_BYPASS].Value = (float)TonexData->Message.PedalData.StateData[TONEX_STATE_OFFSET_START_CAB_BYPASS];
        param_ptr[TONEX_GLOBAL_TEMPO_SOURCE].Value = (float)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TEMPO_SOURCE];        
        
        if (param_ptr[TONEX_GLOBAL_TEMPO_SOURCE].Value == 0)
        {
            // only set this if in global preset mode
            memcpy((void*)&param_ptr[TONEX_GLOBAL_BPM].Value, (void*)&TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BPM], sizeof(float));
        }

        uint16_t freq;
        memcpy((void*)&freq, (void*)&TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TUNING_REF], sizeof(uint16_t));
        param_ptr[TONEX_GLOBAL_TUNING_REFERENCE].Value = (float)freq;

        param_ptr[TONEX_GLOBAL_BYPASS].Value = (float)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_BYPASS_MODE];

        param_ptr[TONEX_GLOBAL_DIRECT_MONITOR].Value = (float)TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_DIRECT_MONITOR];

        tonex_params_release_locked_access();
    }

    tTonexPresetColor* color_ptr;
    // update preset colors
    if (tonex_params_colors_get_locked_access(&color_ptr) == ESP_OK)
    {
        uint8_t data_offset = TONEX_STATE_OFFSET_START_COLORS;
        data_offset += 2; // skip `ba 14` list header
        for (uint16_t preset_index = 0; preset_index < MAX_PRESETS_TONEX_ONE; preset_index++) {
            data_offset += 2; // skip `b9 03` list header

            color_ptr[preset_index].red = tonex_common_parse_value(TonexData->Message.PedalData.StateData, &data_offset);
            color_ptr[preset_index].green = tonex_common_parse_value(TonexData->Message.PedalData.StateData, &data_offset);
            color_ptr[preset_index].blue = tonex_common_parse_value(TonexData->Message.PedalData.StateData, &data_offset);
        }

        tonex_params_release_locked_access();
    }

    // debug
    //ESP_LOG_BUFFER_HEXDUMP(TAG, TonexData->Message.PedalData.StateData, TonexData->Message.PedalData.StateDataLength, ESP_LOG_INFO);
    //tonex_dump_parameters();
    usb_tonex_one_dump_state();

    ESP_LOGI(TAG, "Slot A: %d. Slot B:%d. Slot C:%d. Current slot: %d", (int)TonexData->Message.SlotAPreset, (int)TonexData->Message.SlotBPreset, (int)TonexData->Message.SlotCPreset, (int)TonexData->Message.CurrentSlot);

    return STATUS_OK;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static TonexStatus usb_tonex_one_parse_preset_details(uint8_t* unframed, uint16_t length, uint16_t index)
{
    TonexData->Message.Header.type = TYPE_STATE_PRESET_DETAILS;

    if (length - index > TONEX_MAX_SHORT_PRESET_DATA)
    {
        ESP_LOGE(TAG, "Preset details too long: %d", (int)(length - index));
        return STATUS_INVALID_FRAME;
    }
    TonexData->Message.PedalData.PresetDataLength = length - index;
    memcpy((void*)TonexData->Message.PedalData.PresetData, (void*)&unframed[index], TonexData->Message.PedalData.PresetDataLength);
    ESP_LOGI(TAG, "Saved Preset Details: %d", TonexData->Message.PedalData.PresetDataLength);

    // debug
    //ESP_LOGI(TAG, "Preset Data Rx: %d %d", (int)length, (int)index);
    //ESP_LOG_BUFFER_HEXDUMP(TAG, TonexData->Message.PedalData.PresetData, TonexData->Message.PedalData.PresetDataLength, ESP_LOG_INFO);

    return STATUS_OK;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static TonexStatus usb_tonex_one_parse_param_changed(uint8_t* unframed, uint16_t length, uint16_t index)
{
    uint16_t param_index;
    float value;
    float scaled_value;
    const uint8_t* end = &unframed[length];
    uint16_t data_length = length - index;
    tModellerParameter* param_ptr = NULL;
    uint8_t param_start_marker_global[] = { 0xB9, 0x04, 0x03 };
    uint8_t param_start_marker_param[] = { 0xB9, 0x04, 0x02 };
    uint8_t is_global = 1;
    
    TonexData->Message.Header.type = TYPE_PARAM_CHANGED;

    // try to locate the start of the parameter index
    uint8_t* temp_ptr = memmem((void*)&unframed[index], data_length, (void*)param_start_marker_global, sizeof(param_start_marker_global));
    if (temp_ptr == NULL)
    {
        is_global = 0;
        temp_ptr = memmem((void*)&unframed[index], data_length, (void*)param_start_marker_param, sizeof(param_start_marker_param));
    }
    if ((temp_ptr != NULL) && (end - temp_ptr >= PARAM_CHANGED_LENGTH))
    {
        // skip the start marker
        temp_ptr += sizeof(param_start_marker_global);
        
        // next 2 bytes are the param index
        param_index = *temp_ptr++;
        param_index |= (*temp_ptr << 8);
        temp_ptr++;

        // next should be float start marker
        if (*temp_ptr == 0x88)
        {
            // skip it
            temp_ptr++;

            // get the value
            memcpy((void*)&value, (void*)temp_ptr, sizeof(float));

            if (!isfinite(value))
            {
                ESP_LOGE(TAG, "Parameter %d is not a number", (int)param_index);
            }
            else if (is_global && param_index == 0x00)
            {
                // global volume
                // Big Tonex uses values -40 to +3, and One uses values from 0 to 10.
                // So, scaling the One's values to match the big Tonex
                scaled_value = ((value / 10.0f) * 43.0f) - 40.0f;

                // save it
                if (tonex_params_get_locked_access(&param_ptr) == ESP_OK)
                {
                    param_ptr[TONEX_GLOBAL_MASTER_VOLUME].Value = scaled_value;

                    tonex_params_release_locked_access();
                    midi_feedback_parameter_changed(TONEX_GLOBAL_MASTER_VOLUME, scaled_value);
                    solo_boost_volume_received(scaled_value);
                }

                ESP_LOGI(TAG, "Got global volume: raw:%3.2f  scaled:%3.2f", value, scaled_value);
            }
            else if (!is_global && param_index < TONEX_PARAM_LAST)
            {
                if (tonex_params_get_locked_access(&param_ptr) == ESP_OK)
                {
                    param_ptr[param_index].Value = value;
                    tonex_params_release_locked_access();
                    midi_feedback_parameter_changed(param_index, value);
                }
            }
        }
    }

    // check for preset tempo b9 04 01 
    param_start_marker_global[2] = 0x01;
    
    // try to locate the start of the parameter index
    temp_ptr = memmem((void*)&unframed[index], data_length, (void*)param_start_marker_global, sizeof(param_start_marker_global));
    if ((temp_ptr != NULL) && (end - temp_ptr >= PARAM_CHANGED_LENGTH))
    {       
        // skip the start marker
        temp_ptr += sizeof(param_start_marker_global);
        
        // next 2 bytes are the param index
        param_index = ((*temp_ptr) << 8) | (*(temp_ptr + 1));
        temp_ptr += 2;

        // debug
        //ESP_LOG_BUFFER_HEXDUMP(TAG, temp_ptr, 6, ESP_LOG_INFO);

        // next should be float start marker
        if (*temp_ptr == 0x88)
        {
            // skip it
            temp_ptr++;

            // get the value
            memcpy((void*)&value, (void*)temp_ptr, sizeof(float));

            if ((param_index == 0x01) && isfinite(value))
            {
                // Preset tempo
                if (tonex_params_get_locked_access(&param_ptr) == ESP_OK)
                {
                    // using virtual "Global BPM" for preset bpm
                    param_ptr[TONEX_GLOBAL_BPM].Value = value;

                    tonex_params_release_locked_access();
                    midi_feedback_parameter_changed(TONEX_GLOBAL_BPM, value);
                }

                ESP_LOGI(TAG, "Got preset tempo: %3.2f", value);
            }
        }
    }

    return STATUS_OK;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static uint16_t usb_tonex_one_get_current_active_preset(void)
{
    uint16_t result = 0;

    switch (TonexData->Message.CurrentSlot)
    {
        case A:
        {        
            result = TonexData->Message.SlotAPreset;
        } break;
    
        case B:
        {
            result = TonexData->Message.SlotBPreset;
        } break;
    
        case C:
        default:
        {
            result = TonexData->Message.SlotCPreset;
        } break;
    }
    
    return result;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static Slot usb_tonex_one_slot_for_saving_preset(void)
{
    Slot slot = C;
    switch (control_get_config_item_int(CONFIG_ITEM_SAVE_PRESET_TO_SLOT))
    {
        case SAVE_PRESET_SLOT_CURRENT:
        {
            slot = TonexData->Message.CurrentSlot;
        } break;

        case SAVE_PRESET_SLOT_A:
        {
            slot = A;
        } break;

        case SAVE_PRESET_SLOT_B:
        {
            slot = B;
        } break;

        case SAVE_PRESET_SLOT_C:
        {
            slot = C;
        } break;
    }

    return slot;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static void usb_tonex_one_parse_preset_parameters(uint8_t* raw_data, uint16_t length)
{
    uint8_t preset_tempo_start_marker[] = {0xBA, 0x02}; 
    uint8_t param_start_marker[] = {0xBA, 0x03, 0xBA, 0x6D}; 
    tModellerParameter* param_ptr = NULL;

    const uint8_t* end = &raw_data[length];
    float value;

    ESP_LOGI(TAG, "Parsing Preset parameters");

    // try to locate the 2 floats near the start, one of which is the preset tempo
    uint8_t* temp_ptr = memmem((void*)raw_data, length, (void*)preset_tempo_start_marker, sizeof(preset_tempo_start_marker));
    if ((temp_ptr != NULL) && (end - temp_ptr >= PRESET_TEMPO_LENGTH))
    {
        // skip the start marker
        temp_ptr += sizeof(preset_tempo_start_marker);

        // skip the float value that follows (unknown) 0x88 and 4 bytes
        temp_ptr += 5;

        // should be at the preset tempo, check for float marker
        if (*temp_ptr == 0x88)
        {
            // skip the marker
            temp_ptr++;

            // are we running in preset tempo source mode?
            memcpy((void*)&value, (void*)temp_ptr, sizeof(float));
            if (isfinite(value) && (TonexData->Message.PedalData.StateData[TonexData->Message.PedalData.StateDataLength - TONEX_STATE_OFFSET_END_TEMPO_SOURCE] != 0))
            {
                ESP_LOGI(TAG, "Got Preset tempo value");

                if (tonex_params_get_locked_access(&param_ptr) == ESP_OK)
                {                    
                    param_ptr[TONEX_GLOBAL_BPM].Value = value;

                    tonex_params_release_locked_access();
                }
            }
        }
    }

    // try to locate the start of the first parameter block 
    temp_ptr = memmem((void*)raw_data, length, (void*)param_start_marker, sizeof(param_start_marker));
    if (temp_ptr != NULL)
    {
        // skip the start marker
        temp_ptr += sizeof(param_start_marker);

        // save the offset where the parameters start
        TonexData->Message.PedalData.PresetParameterStartOffset = temp_ptr - raw_data;
        ESP_LOGI(TAG, "Preset parameters offset: %d", (int)TonexData->Message.PedalData.PresetParameterStartOffset);

        if (tonex_params_get_locked_access(&param_ptr) == ESP_OK)
        {
            // params here are start marker of 0x88, followed by a 4-byte float
            for (uint32_t loop = 0; loop < TONEX_PARAM_LAST; loop++)
            {
                if ((end - temp_ptr >= FLOAT_LENGTH) && (*temp_ptr == 0x88))
                {
                    // skip the marker
                    temp_ptr++;

                    // get the value
                    memcpy((void*)&value, (void*)temp_ptr, sizeof(float));
                    param_ptr[loop].Value = isfinite(value) ? value : param_ptr[loop].Value;

                    // skip the float
                    temp_ptr += sizeof(float);
                }
                else
                {
                    ESP_LOGW(TAG, "Unexpected value during Param parse: %d", (int)loop);  
                    break;
                }
            }

            tonex_params_release_locked_access();
        }

        ESP_LOGI(TAG, "Parsing Preset parameters complete");
    }
    else
    {
        ESP_LOGW(TAG, "Parsing Preset parameters failed to find start marker");
    }
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static TonexStatus usb_tonex_one_parse(uint8_t* message, uint16_t inlength)
{
    uint16_t out_len = 0;

    TonexStatus status = tonex_common_remove_framing(message, inlength, FramedBuffer, &out_len);

    if (status != STATUS_OK)
    {
        ESP_LOGE(TAG, "Remove framing failed");
        return STATUS_INVALID_FRAME;
    }
    
    if (out_len < 5)
    {
        ESP_LOGE(TAG, "Message too short");
        return STATUS_INVALID_FRAME;
    }
    
    if ((FramedBuffer[0] != 0xB9) || (FramedBuffer[1] != 0x03))
    {
        ESP_LOGE(TAG, "Invalid header");
        return STATUS_INVALID_FRAME;
    }
    
    tHeader header;
    uint8_t index = 2;
    uint16_t type = tonex_common_parse_value(FramedBuffer, &index);

    switch (type)
    {
        case 0x0306:
        {
            header.type = TYPE_STATE_UPDATE;
        } break;

        case 0x0304:
        {
            // preset details summary
            header.type = TYPE_STATE_PRESET_DETAILS;
        } break;

        case 0x0303:
        {
            // preset details in full
            header.type = TYPE_STATE_PRESET_DETAILS_FULL;
        } break;

        case 0x02:
        {
            header.type = TYPE_HELLO;
        } break;

        case 0x0309:
        {           
            header.type = TYPE_PARAM_CHANGED;
        } break;

        default:
        {
            ESP_LOGI(TAG, "Unknown type %d", (int)type);
            header.type = TYPE_UNKNOWN;
        } break;
    };
    
    header.size = tonex_common_parse_value(FramedBuffer, &index);
    header.unknown = tonex_common_parse_value(FramedBuffer, &index);

    ESP_LOGI(TAG, "usb_tonex_one_parse: type: %d size: %d", (int)header.type, (int)header.size);

    if ((out_len - index) != header.size)
    {
        ESP_LOGE(TAG, "Invalid message size");
        return STATUS_INVALID_FRAME;
    }

    // make sure we don't trip the task watchdog
    vTaskDelay(pdMS_TO_TICKS(5));

    // check message type
    switch (header.type)
    {
        case TYPE_HELLO:
        {
            ESP_LOGI(TAG, "Hello response");
            memcpy((void*)&TonexData->Message.Header,  (void*)&header, sizeof(header));        
            return STATUS_OK;
        }

        case TYPE_STATE_UPDATE:
        {
            return usb_tonex_one_parse_state(FramedBuffer, out_len, index);
        }
        
        case TYPE_STATE_PRESET_DETAILS:
        {
            return usb_tonex_one_parse_preset_details(FramedBuffer, out_len, index);
        }

        case TYPE_STATE_PRESET_DETAILS_FULL:
        {
            // don't need to process this anymore, thanks to IK new parameter comms :)
            TonexData->Message.Header.type = TYPE_STATE_PRESET_DETAILS_FULL;
            return STATUS_OK;
        }

        case TYPE_PARAM_CHANGED:
        {
            return usb_tonex_one_parse_param_changed(FramedBuffer, out_len, index);
        } break;

        default:
        {
            ESP_LOGI(TAG, "Unknown structure. Skipping.");            
            memcpy((void*)&TonexData->Message.Header, (void*)&header, sizeof(header));
            return STATUS_OK;
        }
    };
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static void show_message(const char* text)
{
    UI_ShowToast((char*)ui_text(text));
}

static void usb_tonex_one_backup_received(const char* name, const uint8_t* data, uint16_t length)
{
    switch (tone_backup_receive(name, data, length, last_message_time))
    {
        case TONE_BACKUP_NEXT:
        {
            usb_tonex_one_request_preset_details(tone_backup_get_wanted(), 0);
        } break;

        case TONE_BACKUP_COMPLETE:
        {
            control_request_save_tone_backup();
        } break;

        case TONE_BACKUP_WAIT:
        default:
        {
            // the timeout goes on from here
        } break;
    }
}

static esp_err_t usb_tonex_one_process_single_message(uint8_t* data, uint16_t length)
{
    uint8_t* temp_ptr;
    uint16_t current_preset;

    last_message_time = pdTICKS_TO_MS(xTaskGetTickCount());

    // check if we got a complete message(s)
    if ((length >= 2) && (data[0] == 0x7E) && (data[length - 1] == 0x7E))
    {
        ESP_LOGI(TAG, "Processing messages len: %d", (int)length);
        TonexStatus status = usb_tonex_one_parse(data, length);

        if (status != STATUS_OK)
        {
            ESP_LOGE(TAG, "Error parsing message: %d", (int)status);
        }
        else
        {
            ESP_LOGI(TAG, "Message Header type: %d", (int)TonexData->Message.Header.type);

            // check what we got
            switch (TonexData->Message.Header.type)
            {
                case TYPE_STATE_UPDATE:
                {
                    current_preset = usb_tonex_one_get_current_active_preset();
                    ESP_LOGI(TAG, "Received State Update. Current slot: %d. Preset: %d", (int)TonexData->Message.CurrentSlot, (int)current_preset);
                    
                    // debug
                    //ESP_LOG_BUFFER_HEXDUMP(TAG, data, length, ESP_LOG_INFO);

                    TonexData->TonexState = COMMS_STATE_READY;   

                    preset_change_state_received(current_preset);
                    tone_sync_preset_leaving(current_preset);

                    // values that are still being sent belong to the old preset
                    tone_snapshot_check_active(current_preset);
                    tone_origin_check_active(current_preset);

                    if (tone_backup_is_reading())
                    {
                        // the preset may have been changed on the pedal, its details would mix with the replies
                        tone_backup_fail(last_message_time);
                    }

                    if (boot_init_needed)
                    {
                        tone_origin_start(current_preset);

                        // start getting preset names
                        usb_tonex_one_request_preset_details(boot_preset_request, 0);
                        boot_init_needed = 0;
                    }
                    else
                    {
                        // if we have messages waiting in the queue, it will trigger another
                        // change that will overwrite this one. Skip the UI refresh to save time
                        if (usb_commands_waiting() == 0)
                        {
                            // signal to refresh param UI with Globals
                            UI_RefreshParameterValues();

                                                     
                            // refresh the footswitch leds
                            control_update_footswitch_leds();
                        }
                    }
                } break;

                case TYPE_STATE_PRESET_DETAILS:
                {
                    // without the framing: "data" still has escaped bytes, which shift all values after them
                    data = TonexData->Message.PedalData.PresetData;
                    length = TonexData->Message.PedalData.PresetDataLength;

                    // locate the ToneOnePresetByteMarker[] to get preset name
                    temp_ptr = memmem((void*)data, length, (void*)ToneOnePresetByteMarker, sizeof(ToneOnePresetByteMarker));
                    memset((void*)preset_name, 0, sizeof(preset_name));
                    if (temp_ptr != NULL)
                    {
                        ESP_LOGI(TAG, "Got preset name");

                        // grab name
                        temp_ptr += sizeof(ToneOnePresetByteMarker);
                        size_t available = &data[length] - temp_ptr;
                        memcpy((void*)preset_name, (void*)temp_ptr, (available < TONEX_ONE_RESP_OFFSET_PRESET_NAME_LEN) ? available : TONEX_ONE_RESP_OFFSET_PRESET_NAME_LEN);
                        utf8_text_repair(preset_name);
                    }

                    if (tone_backup_is_reading())
                    {
                        usb_tonex_one_backup_received((temp_ptr != NULL) ? preset_name : "", data, length);
                        break;
                    }

                    current_preset = usb_tonex_one_get_current_active_preset();

                    if (boot_preset_request < MAX_PRESETS_TONEX_ONE) 
                    {
                        tone_backup_note_name(boot_preset_request, preset_name);
                        tone_origin_receive(boot_preset_request, preset_name, data, length);

                        // save preset name 
                        control_sync_preset_name(boot_preset_request, preset_name);

                        // get next preset name
                        boot_preset_request++;
                        usb_tonex_one_request_preset_details(boot_preset_request, 0);
                    } 
                    else if (boot_preset_request == MAX_PRESETS_TONEX_ONE) 
                    {
                        if (tone_origin_finish())
                        {
                            control_request_save_tone_origin(false);
                        }

                        // all other preset nammes grabbed, get current preset details
                        boot_preset_request++;
                        usb_tonex_one_request_preset_details(current_preset, 0);
                    } 
                    else 
                    {
                        ESP_LOGI(TAG, "Received State Update. Current slot: %d. Preset: %d", (int)TonexData->Message.CurrentSlot, (int)current_preset);
                        
                        preset_change_details_received();

                        if (!is_synced)
                        {
                            // they were set to what the screen showed before the tone was known
                            usb_commands_clear_values();
                            solo_boost_pedal_connected();
                        }

                        // make sure we are showing the correct preset as active                
                        control_sync_preset_details(current_preset, preset_name);

                        // read the preset params
                        usb_tonex_one_parse_preset_parameters(data, length);

                        // keep the tone as it was loaded, so that edits can be undone
                        tone_snapshot_preset_loaded(current_preset);

                        // when presets change quickly, this can still be the one before
                        if (strcmp(preset_name, tone_backup_get_synced_name(current_preset)) == 0)
                        {
                            tone_sync_preset_loaded(current_preset, preset_name);
                        }

                        // if we have messages waiting in the queue, it will trigger another
                        // change that will overwrite this one. Skip the UI refresh to save time
                        if (usb_commands_waiting() == 0)
                        {
                            // signal to refresh param UI
                            UI_RefreshParameterValues();

                                                     
                            // refresh the footswitch leds
                            control_update_footswitch_leds();
                        }

                        if (boot_global_request)
                        {
                            // request global volume
                            usb_tonex_one_request_master_volume();

                            boot_global_request = 0;
                        }

                        is_synced = true;
                        control_set_sync_complete();
                        
                        // debug dump parameters
                        //tonex_dump_parameters();
                    }
                } break;

                case TYPE_HELLO:
                {
                    ESP_LOGI(TAG, "Received Hello");

                    // get current state
                    usb_tonex_one_request_state();
                    TonexData->TonexState = COMMS_STATE_GET_STATE;

                    // flag that we need to do the boot init procedure
                    boot_init_needed = 1;
                    is_synced = false;
                    preset_change.is_waiting = false;
                    next_song.is_waiting = false;
                    boot_global_request = 1;
                    boot_preset_request = 0;

                    // show sync message
                    UI_SetPresetLabel(0, "Syncing....");
                } break;

                case TYPE_PARAM_CHANGED:
                {
                    // the value is already stored. Nothing of an earlier message may be handled again
                    if (usb_commands_waiting() == 0)
                    {
                        UI_RefreshParameterValues();
                        control_update_footswitch_leds();
                    }
                } break;

                case TYPE_STATE_PRESET_DETAILS_FULL:
                {
                    // ignore
                    ESP_LOGI(TAG, "Received Preset details full");
                } break;

                default:
                {
                    ESP_LOGI(TAG, "Message unknown %d", (int)TonexData->Message.Header.type);
                } break;
            }
        }

        return ESP_OK;
    }
    else
    {
        ESP_LOGW(TAG, "Missing start or end bytes. %d, %d, %d", (int)length, (int)data[0], (int)data[length - 1]);
        //ESP_LOG_BUFFER_HEXDUMP(TAG, data, length, ESP_LOG_INFO);
        return ESP_FAIL;
    }
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static void usb_tonex_one_handle_message(uint8_t* message, uint16_t length)
{
    usb_tonex_one_process_single_message(message, length);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
static volatile tInputBufferEntry* usb_tonex_one_get_oldest_rx_buffer(void)
{
    volatile tInputBufferEntry* oldest = NULL;

    for (uint8_t loop = 0; loop < MAX_INPUT_BUFFERS; loop++)
    {
        // signed difference, so this keeps working when the sequence wraps
        if (InputBuffers[loop].ReadyToRead
          && ((oldest == NULL) || ((int32_t)(InputBuffers[loop].Sequence - oldest->Sequence) < 0)))
        {
            oldest = &InputBuffers[loop];
        }
    }

    return oldest;
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
// the screen shows the values of the pedal again
static void show_not_sent(void)
{
    ESP_LOGE(TAG, "The pedal doesn't take a message");
    UI_RefreshParameterValues();
    control_update_footswitch_leds();
    show_message("The pedal doesn't respond");
}

// the new value only counts when it has arrived
static bool usb_tonex_one_change_parameter(uint16_t index, float value)
{
    if (usb_tonex_one_send_single_parameter(index, value) != ESP_OK)
    {
        return false;
    }
    tonex_common_modify_parameter(index, value);
    return true;
}

// the state was changed here already, so take it from the pedal again
static void state_not_sent(void)
{
    show_not_sent();
    usb_tonex_one_request_state();
}

// the answer to a preset change was lost, or the change itself
static void preset_change_check(void)
{
    uint32_t now = pdTICKS_TO_MS(xTaskGetTickCount());

    if (!preset_change.is_waiting || (now - preset_change.since_ms < CHANGE_TIMEOUT_MS))
    {
        return;
    }
    if (preset_change.attempts >= CHANGE_ATTEMPTS)
    {
        preset_change.is_waiting = false;
        show_not_sent();
        return;
    }
    ESP_LOGW(TAG, "No answer to preset %d, asking again", (int)preset_change.preset);
    preset_change.attempts++;
    preset_change.since_ms = now;
    preset_change.is_asked_again = true;
    preset_change.is_state_received = false;
    usb_tonex_one_request_state();
}

static void usb_tonex_one_change_preset(uint16_t preset)
{
    uint16_t old_preset = usb_tonex_one_get_current_active_preset();
    bool is_waiting = preset_change.is_waiting;

    // the next song comes after its preset
    next_song.is_waiting = false;
    tone_sync_preset_leaving(preset);
    tone_snapshot_preset_changing(preset);

    if (usb_tonex_one_set_preset_in_slot(preset, usb_tonex_one_slot_for_saving_preset(), 1, true) != ESP_OK)
    {
        preset_change_started(old_preset);
        state_not_sent();
        usb_tonex_one_request_preset_details(old_preset, 0);
    }
    else if (is_waiting || (preset != old_preset))
    {
        // the same preset again only switches the bypass, its tone may not be sent again
        preset_change_started(preset);
    }
}

static void next_song_check(void)
{
    uint16_t active_preset = usb_tonex_one_get_current_active_preset();

    if (!next_song.is_waiting)
    {
        return;
    }
    if (usb_tonex_one_get_selected_preset() != next_song.preset)
    {
        // another one was chosen meanwhile, or the change failed
        next_song.is_waiting = false;
        return;
    }
    if ((next_song.boost != SONG_BOOST_KEEP) && (active_preset == next_song.preset))
    {
        // before the tone is there, or a preset with the boost on would be loud for a moment
        solo_boost_request(next_song.preset, next_song.boost == SONG_BOOST_ON);
        next_song.boost = SONG_BOOST_KEEP;
    }
    if (preset_change.is_waiting || !tone_snapshot_is_loaded(active_preset))
    {
        return;
    }

    next_song.is_waiting = false;
    if (next_song.scene > 0)
    {
        tone_snapshot_start_scene(next_song.preset, next_song.scene - 1, active_preset);
    }
    if (next_song.bpm > 0)
    {
        usb_modify_parameter(TONEX_GLOBAL_BPM, next_song.bpm);
    }
}

static void usb_tonex_one_load_into_slot(uint16_t preset, Slot slot)
{
    uint16_t old_preset = usb_tonex_one_get_current_active_preset();
    bool is_heard = (TonexData->Message.CurrentSlot == slot) && (preset != usb_tonex_one_get_selected_preset());

    ESP_LOGI(TAG, "Loading preset %d to slot %d via MIDI", (int)preset, (int)slot);
    if (is_heard)
    {
        tone_sync_preset_leaving(preset);
        tone_snapshot_preset_changing(preset);
    }
    if (usb_tonex_one_set_preset_in_slot(preset, slot, 0, false) != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to load preset %d", (int)preset);
        if (is_heard)
        {
            preset_change_started(old_preset);
        }
        state_not_sent();
        if (is_heard)
        {
            usb_tonex_one_request_preset_details(old_preset, 0);
        }
    }
    else if (is_heard)
    {
        preset_change_started(preset);
    }
}

static void usb_tonex_one_restore_next_parameter(void)
{
    uint16_t index;
    float value;

    if (tone_snapshot_get_next_change(&index, &value))
    {
        if (!usb_tonex_one_change_parameter(index, value))
        {
            tone_sync_send_failed();
            show_not_sent();
        }
        return;
    }

    ESP_LOGI(TAG, "Tone restore complete");
    UI_RefreshParameterValues();
    control_update_footswitch_leds();
    if (!tone_snapshot_is_scene())
    {
        UI_ShowToast((char*)ui_text("Tone restored"));
    }
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
void usb_tonex_one_handle(class_driver_t* driver_obj)
{        
    tUSBMessage message;

    if (TonexData == NULL)
    {
        // there was no memory for it
        vTaskDelay(pdMS_TO_TICKS(100));
        return;
    }

    if (!is_synced && (pdTICKS_TO_MS(xTaskGetTickCount()) - last_message_time > SYNC_TIMEOUT_MS))
    {
        // a lost message would leave it at "Syncing" for ever
        ESP_LOGW(TAG, "No reply during sync, starting again");
        last_message_time = pdTICKS_TO_MS(xTaskGetTickCount());
        TonexData->TonexState = COMMS_STATE_IDLE;
    }

    // check state
    switch (TonexData->TonexState)
    {
        case COMMS_STATE_IDLE:
        default:
        {
            // do the hello 
            if (usb_tonex_one_hello() == ESP_OK)
            {
                TonexData->TonexState = COMMS_STATE_HELLO;
            }
            else
            {
                ESP_LOGI(TAG, "Send Hello failed");
            }
        } break;

        case COMMS_STATE_HELLO:
        {
            // waiting for response to arrive
        } break;

        case COMMS_STATE_READY:
        {
            if (tone_backup_is_reading())
            {
                // commands wait until it is done
                if (tone_backup_check_failed(pdTICKS_TO_MS(xTaskGetTickCount())))
                {
                    show_message("Tones not backed up");
                    usb_tonex_one_request_preset_details(usb_tonex_one_get_current_active_preset(), 0);
                }
                break;
            }

            // While the names are read, the answer to a command would be taken for the next name
            if (is_synced && usb_commands_take(&message))
            {
                ESP_LOGI(TAG, "Got Input message: %d. Queue: %d", message.Command, usb_commands_waiting());

                // process it
                switch (message.Command)
                {
                    case USB_COMMAND_SET_PRESET:
                    {
                        if (message.Payload < MAX_PRESETS_TONEX_ONE)
                        {
                            usb_tonex_one_change_preset(message.Payload);
                        }
                    } break;
                    
                    case USB_COMMAND_LOAD_PRESET_TO_SLOT_A:
                    {
                        if (message.Payload < MAX_PRESETS_TONEX_ONE)
                        {
                            usb_tonex_one_load_into_slot(message.Payload, A);
                        }
                        else
                        {
                            ESP_LOGW(TAG, "Invalid preset index %d for Slot A (max %d)", (int)message.Payload, MAX_PRESETS_TONEX_ONE - 1);
                        }
                    } break;
                    
                    case USB_COMMAND_LOAD_PRESET_TO_SLOT_B:
                    {
                        if (message.Payload < MAX_PRESETS_TONEX_ONE)
                        {
                            usb_tonex_one_load_into_slot(message.Payload, B);
                        }
                        else
                        {
                            ESP_LOGW(TAG, "Invalid preset index %d for Slot B (max %d)", (int)message.Payload, MAX_PRESETS_TONEX_ONE - 1);
                        }
                    } break;   
                    
                    case USB_COMMAND_SET_AB_SLOTS:
                    {
                        uint16_t preset_a = (message.Payload >> 8) & 0xFF;
                        uint16_t preset_b = message.Payload & 0xFF;

                        if ((preset_a < MAX_PRESETS_TONEX_ONE) && (preset_b < MAX_PRESETS_TONEX_ONE))
                        {
                            ESP_LOGI(TAG, "Set AB slots via MIDI. A: %d B: %d", (int)preset_a, (int)preset_b);
                            tone_snapshot_preset_changing(preset_a);
                            if (usb_tonex_one_set_ab_slots(preset_a, preset_b) != ESP_OK)
                            {
                                ESP_LOGE(TAG, "Failed to set AB slots A:%d B:%d", (int)preset_a, (int)preset_b);
                                state_not_sent();
                            }
                            preset_change_started(preset_a);
                        }
                        else
                        {
                            ESP_LOGW(TAG, "Invalid AB slot presets A:%d B:%d (max %d)", (int)preset_a, (int)preset_b, MAX_PRESETS_TONEX_ONE - 1);
                        }
                    } break;
                    
                    case USB_COMMAND_MODIFY_PARAMETER:
                    {
                        if (message.Payload < TONEX_PARAM_LAST)
                        {
                            if (!usb_tonex_one_change_parameter(message.Payload, message.PayloadFloat))
                            {
                                show_not_sent();
                            }
                        }
                        else if (message.Payload < TONEX_GLOBAL_LAST)
                        {
                            if (usb_tonex_one_modify_global(message.Payload, message.PayloadFloat) != ESP_OK)
                            {
                                state_not_sent();
                            }
                        }
                        else
                        {
                            ESP_LOGW(TAG, "Attempt to modify unknown param %d", (int)message.Payload);
                        }
                    } break;

                    case USB_COMMAND_SAVE_PRESET:
                    {
                        // Tonex One uses auto save, nothing needed
                    } break;

                    case USB_COMMAND_LOAD_SCENE:
                    {
                        tone_snapshot_start_scene(message.Payload >> 8, message.Payload & 0xFF, usb_tonex_one_get_current_active_preset());
                    } break;

                    case USB_COMMAND_BACKUP_TONES:
                    {
                        if (!is_synced || tone_snapshot_is_restoring())
                        {
                            show_message("Tones not backed up");
                            break;
                        }
                        show_message("Reading the tones...");
                        tone_backup_start(pdTICKS_TO_MS(xTaskGetTickCount()));
                        usb_tonex_one_request_preset_details(tone_backup_get_wanted(), 0);
                    } break;

                    case USB_COMMAND_RESTORE_BACKUP:
                    {
                        if (!is_synced || !tone_snapshot_start_backup(usb_tonex_one_get_current_active_preset()))
                        {
                            show_message("Nothing to restore");
                            break;
                        }
                        tone_sync_backup_restored();
                    } break;

                    case USB_COMMAND_RESET_EFFECT:
                    {
                        if (!is_synced || !tone_snapshot_start_origin(usb_tonex_one_get_current_active_preset(), (tToneEffect)message.Payload))
                        {
                            show_message("No reference tone yet");
                        }
                    } break;

                    case USB_COMMAND_PLAY_SONG:
                    {
                        next_song.is_waiting = true;
                        next_song.boost = (message.Payload >> 24) & 0xFF;
                        next_song.preset = (message.Payload >> 16) & 0xFF;
                        next_song.scene = (message.Payload >> 8) & 0xFF;
                        next_song.bpm = message.Payload & 0xFF;
                    } break;

                    case USB_COMMAND_COMPARE_TONES:
                    {
                        if (tone_snapshot_is_restoring())
                        {
                            show_message("The tone is still loading. Try again.");
                        }
                        else if (!tone_snapshot_start_compare(usb_tonex_one_get_current_active_preset()))
                        {
                            show_message("Nothing was changed yet");
                        }
                        else
                        {
                            show_message((tone_snapshot_get_compare_side() == COMPARE_A) ? "A: before the changes" : "B: with the changes");
                        }
                    } break;

                    case USB_COMMAND_PASTE_EFFECT:
                    {
                        if (tone_snapshot_is_restoring())
                        {
                            // the rest of the other tone would never be sent
                            show_message("The tone is still loading. Try again.");
                            break;
                        }
                        show_message(tone_snapshot_start_paste(usb_tonex_one_get_current_active_preset(), (tToneEffect)message.Payload)
                            ? "Pasted" : "Nothing to paste");
                    } break;

                    case USB_COMMAND_KEEP_TONE:
                    {
                        if (is_synced && tone_snapshot_keep_origin(usb_tonex_one_get_current_active_preset()))
                        {
                            control_request_save_tone_origin(true);
                        }
                        else
                        {
                            show_message("Not saved");
                        }
                    } break;

                    case USB_COMMAND_ANSWER_TONE_SYNC:
                    {
                        tone_sync_answer(message.Payload >> 8, (tToneAnswer)(message.Payload & 0xFF), usb_tonex_one_get_current_active_preset());
                    } break;

                    case USB_COMMAND_RESTORE_TONE:
                    {
                        if (!tone_snapshot_start_restore(usb_tonex_one_get_current_active_preset()))
                        {
                            UI_ShowToast((char*)ui_text("Nothing to restore"));
                        }
                    } break;
                }
            }
            else if (tone_snapshot_is_restoring())
            {
                // one parameter per pass, so that replies from the pedal are handled in between
                usb_tonex_one_restore_next_parameter();
            }

            if (is_synced)
            {
                preset_change_check();
                next_song_check();
                tone_sync_run(usb_tonex_one_get_current_active_preset(), pdTICKS_TO_MS(xTaskGetTickCount()));
            }
        } break;

        case COMMS_STATE_GET_STATE:
        {
            // waiting for state data
        } break;
    }

    // check if we have received anything (via RX interrupt)
    volatile tInputBufferEntry* rx_entry;
    while ((rx_entry = usb_tonex_one_get_oldest_rx_buffer()) != NULL)
    {
        ESP_LOGI(TAG, "Got data via CDC %d", rx_entry->Length);

        // debug
        //ESP_LOG_BUFFER_HEXDUMP(TAG, rx_entry->Data, rx_entry->Length, ESP_LOG_INFO);

        // process all messages received (may be multiple messages appended, or part of one)
        message_reassembler_feed(&reassembler, (uint8_t*)rx_entry->Data, rx_entry->Length, usb_tonex_one_handle_message);

        // set buffer as available
        rx_entry->ReadyToRead = 0;
        rx_entry->ReadyToWrite = 1;

        vTaskDelay(pdMS_TO_TICKS(2));
    }

    vTaskDelay(pdMS_TO_TICKS(2));
}

// After a restart of the controller, the pedal was not switched off and can still be busy with the old connection
static void open_pedal(const cdc_acm_host_device_config_t* config)
{
    for (uint8_t attempt = 0; attempt < OPEN_ATTEMPTS; attempt++)
    {
        esp_err_t err = cdc_acm_host_open(IK_MULTIMEDIA_USB_VENDOR, TONEX_ONE_PRODUCT_ID, TONEX_ONE_CDC_INTERFACE_INDEX, config, &cdc_dev);
        if ((err == ESP_OK) && (cdc_dev != NULL))
        {
            return;
        }
        ESP_LOGE(TAG, "Pedal not opened: %s", esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(OPEN_RETRY_MS));
    }
    esp_restart();
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
void usb_tonex_one_init(class_driver_t* driver_obj)
{
    // allocate RX buffers in PSRAM
    InputBuffers = heap_caps_malloc(sizeof(tInputBufferEntry) * MAX_INPUT_BUFFERS, MALLOC_CAP_SPIRAM);
    if (InputBuffers == NULL)
    {
        ESP_LOGE(TAG, "Failed to allocate input buffers!");
        return;
    }

    // set all buffers as ready for writing
    for (uint8_t loop = 0; loop < MAX_INPUT_BUFFERS; loop++)
    {
        memset((void*)InputBuffers[loop].Data, 0, TONEX_RX_TEMP_BUFFER_SIZE);
        InputBuffers[loop].ReadyToWrite = 1;
        InputBuffers[loop].ReadyToRead = 0;
    }

    // more big buffers in PSRAM
    TxBuffer = heap_caps_malloc(TONEX_RX_TEMP_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
    if (TxBuffer == NULL)
    {
        ESP_LOGE(TAG, "Failed to allocate TxBuffer buffer!");
        return;
    }
    
    FramedBuffer = heap_caps_malloc(TONEX_RX_TEMP_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
    if (FramedBuffer == NULL)
    {
        ESP_LOGE(TAG, "Failed to allocate FramedBuffer buffer!");
        return;
    }

    PartialMessageBuffer = heap_caps_malloc(TONEX_RX_TEMP_BUFFER_SIZE, MALLOC_CAP_SPIRAM);
    if (PartialMessageBuffer == NULL)
    {
        ESP_LOGE(TAG, "Failed to allocate PartialMessageBuffer buffer!");
        return;
    }
    message_reassembler_init(&reassembler, PartialMessageBuffer, TONEX_RX_TEMP_BUFFER_SIZE);
    tone_snapshot_reset();
    tone_memory_reset();
    solo_boost_pedal_connected();
    tone_backup_stop();
    is_synced = false;
    preset_change.is_waiting = false;

    if (was_connected)
    {
        // what was touched while the pedal was away must not change its tones now
        usb_commands_clear();
    }
    // no value of the controller means anything before the first tone is read. A preset may be chosen already
    usb_commands_clear_values();
    was_connected = true;

    TonexData = heap_caps_malloc(sizeof(tTonexData), MALLOC_CAP_SPIRAM);
    if (TonexData == NULL)
    {
        ESP_LOGE(TAG, "Failed to allocate TonexData buffer!");
        return;
    }

    memset((void*)TonexData, 0, sizeof(tTonexData));
    TonexData->TonexState = COMMS_STATE_IDLE;

    // code from ESP support forums, work around start. Refer to https://www.esp32.com/viewtopic.php?t=30601
    // Relates to this:
    // 
    // Endpoint Descriptor:
    // ------------------------------
    // 0x07	bLength
    // 0x05	bDescriptorType
    // 0x87	bEndpointAddress  (IN endpoint 7)
    // 0x02	bmAttributes      (Transfer: Bulk / Synch: None / Usage: Data)
    // 0x0040	wMaxPacketSize    (64 bytes)
    // 0x00	bInterval         
    // *** ERROR: Invalid wMaxPacketSize. Must be 512 bytes in high speed mode.

    //Endpoint Descriptor:
    //------------------------------
    // 0x07	bLength
    // 0x05	bDescriptorType
    // 0x07	bEndpointAddress  (OUT endpoint 7)
    // 0x02	bmAttributes      (Transfer: Bulk / Synch: None / Usage: Data)
    // 0x0200	wMaxPacketSize    (512 bytes)   <= invalid for full speed mode we are using here
    // 0x00	bInterval         
    const usb_config_desc_t* config_desc;
    ESP_ERROR_CHECK(usb_host_get_active_config_descriptor(driver_obj->dev_hdl, &config_desc));

    // fix wMaxPacketSize
    int off = 0;
    uint16_t wTotalLength = config_desc->wTotalLength;
    const usb_standard_desc_t *next_desc = (const usb_standard_desc_t *)config_desc;
    if (next_desc)
    {
        do
        {
            if (next_desc->bDescriptorType == USB_B_DESCRIPTOR_TYPE_ENDPOINT)
            {
                usb_ep_desc_t *mod_desc = (usb_ep_desc_t *)next_desc;
                if (mod_desc->wMaxPacketSize > 64)
                {
                    ESP_LOGW(TAG, "EP 0x%02X with wrong wMaxPacketSize %d - fixed to 64", mod_desc->bEndpointAddress, mod_desc->wMaxPacketSize);
                    mod_desc->wMaxPacketSize = 64;
                }
            }

            next_desc = usb_parse_next_descriptor(next_desc, wTotalLength, &off);
        } while (next_desc != NULL);
    }
    // code from forums, work around end

    // install CDC host driver
    ESP_ERROR_CHECK(cdc_acm_host_install(NULL));

    ESP_LOGI(TAG, "Opening CDC ACM device 0x%04X:0x%04X", IK_MULTIMEDIA_USB_VENDOR, TONEX_ONE_PRODUCT_ID);

    // set the config
    const cdc_acm_host_device_config_t dev_config = {
        .connection_timeout_ms = 1000,
        .out_buffer_size = TONEX_USB_TX_BUFFER_SIZE,
        .in_buffer_size = TONEX_RX_TEMP_BUFFER_SIZE,
        .user_arg = NULL,
        .event_cb = NULL,
        .data_cb = usb_tonex_one_handle_rx
    };

    // release the reserved large buffers space we malloc'd at boot
    tonex_common_release_memory();

    // debug
    //heap_caps_print_heap_info(MALLOC_CAP_DMA);

    // open it
    open_pedal(&dev_config);
    
    //cdc_acm_host_desc_print(cdc_dev);
    vTaskDelay(pdMS_TO_TICKS(100));

    ESP_LOGI(TAG, "Setting up line coding");

    cdc_acm_line_coding_t line_coding;
    if (cdc_acm_host_line_coding_get(cdc_dev, &line_coding) == ESP_OK)
    {
        ESP_LOGI(TAG, "Line Get: Rate: %d, Stop bits: %d, Parity: %d, Databits: %d", (int)line_coding.dwDTERate, (int)line_coding.bCharFormat, (int)line_coding.bParityType, (int)line_coding.bDataBits);
    }
    else
    {
        ESP_LOGE(TAG, "Get line coding failed");
    }

    // set line coding
    ESP_LOGI(TAG, "Set line coding");
    cdc_acm_line_coding_t new_line_coding = {
        .dwDTERate = 115200,
        .bCharFormat = 0,
        .bParityType = 0,
        .bDataBits = 8
    };

    if (cdc_acm_host_line_coding_set(cdc_dev, &new_line_coding) != ESP_OK)
    {
        ESP_LOGE(TAG, "Set line coding failed");
    }

    // disable flow control
    ESP_LOGI(TAG, "Set line state");
    if (cdc_acm_host_set_control_line_state(cdc_dev, true, true) != ESP_OK)
    {
        ESP_LOGE(TAG, "Set line state failed");
    }

    // let things finish init and settle
    vTaskDelay(pdMS_TO_TICKS(250));
    last_message_time = pdTICKS_TO_MS(xTaskGetTickCount());

    // update UI
    control_set_usb_status(1);
}

/****************************************************************************
* NAME:        
* DESCRIPTION: 
* PARAMETERS:  
* RETURN:      
* NOTES:       
*****************************************************************************/
void usb_tonex_one_deinit(void)
{
    uint16_t preset;

    if (is_synced && tone_sync_take_unsaved(&preset))
    {
        control_request_save_tone_memory(preset);
    }

    // close USB
    cdc_acm_host_close(cdc_dev);
    vTaskDelay(200);
    cdc_dev = NULL;

    esp_err_t err = cdc_acm_host_uninstall();
    if (err != ESP_OK)
    {
        // connecting again would fail
        ESP_LOGE(TAG, "USB driver not removed (%s), restarting", esp_err_to_name(err));
        esp_restart();
    }

    // dealloc mem
    free((void*)InputBuffers);
    InputBuffers = NULL;

    free((void*)TxBuffer);    
    TxBuffer = NULL;

    free((void*)FramedBuffer);
    FramedBuffer = NULL;

    free((void*)PartialMessageBuffer);
    PartialMessageBuffer = NULL;

    free((void*)TonexData);
    TonexData = NULL;

    boot_init_needed = 0;
    boot_global_request = 0;
    boot_preset_request = 0;

    // preallocate big memory again, ready for freeing on reconnect
    tonex_common_preallocate_memory();
}
