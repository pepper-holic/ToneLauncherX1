#pragma once

#include <stdint.h>
#include "lvgl.h"

// Pixels of a picture in the flash, with color and opacity. NULL if there is none. Close it before the next one
const uint8_t* skin_image_open(uint8_t skin, lv_img_header_t* header);
void skin_image_close(void);
