#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "usb/cdc_acm_host.h"
#include "usb_comms.h"

#define USB_PRESETS     20

typedef struct
{
    uint32_t time_ms;
    int locks;
    uint32_t lock_errors;
    cdc_acm_data_callback_t receive;
    uint8_t sent[1200];
    size_t sent_length;
    uint32_t sent_count;
    bool send_fails;
    uint32_t failures_left;         // of the next messages, then it works again
    char names[USB_PRESETS][34];
    uint16_t preset;
    uint32_t preset_shown;
    uint32_t bad_presets;
    uint32_t refreshes;
    uint32_t feedbacks;
    uint32_t backups;
    uint32_t origins;
    bool is_kept_by_user;
    uint32_t memory_saves;
    uint32_t tone_sync;
    uint32_t toggle_bypass;
    bool is_synced;
    uint32_t shown_preset;      // on the screen
    char toast[80];
    uint16_t param;                 // the last one that was asked for
    float value;
    uint32_t volume_changes;
} tUsbState;

extern tUsbState usb_state;
