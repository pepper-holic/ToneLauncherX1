#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "esp_lcd_panel_rgb.h"
#include "lvgl.h"

// Draws a frame in the buffer that isn't shown, then shows it at once. Otherwise the parts of a frame
// become visible one after the other, and a list seems to wobble while it scrolls
esp_err_t display_flush_init(esp_lcd_panel_handle_t panel, uint16_t width, uint16_t height);
void display_flush(lv_disp_drv_t* driver, const lv_area_t* area, lv_color_t* pixels);

// for the panel, from its interrupt
bool display_flush_frame_sent(esp_lcd_panel_handle_t panel, const esp_lcd_rgb_panel_event_data_t* event_data, void* user_data);
