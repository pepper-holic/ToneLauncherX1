#pragma once

#include "esp_lcd_panel_rgb.h"

esp_err_t esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t panel, int x1, int y1, int x2, int y2, const void* pixels);
