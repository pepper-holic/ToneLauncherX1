#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifndef ESP_ERR_NO_MEM
#define ESP_ERR_NO_MEM 0x101
#endif

typedef void* esp_lcd_panel_handle_t;
typedef struct
{
    int unused;
} esp_lcd_rgb_panel_event_data_t;

esp_err_t esp_lcd_rgb_panel_get_frame_buffer(esp_lcd_panel_handle_t panel, uint32_t count, void** first, ...);
