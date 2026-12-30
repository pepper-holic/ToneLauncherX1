#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

// Each slot holds one decoded LVGL image. Opening another skin in that
// slot replaces its contents. Detach any LVGL user before doing so.
typedef struct
{
    uint8_t* buffer;
} tSkinImage;

const uint8_t* skin_image_open(tSkinImage* slot, uint8_t skin, lv_img_header_t* header);
void skin_image_close(tSkinImage* slot);
bool skin_image_show(lv_obj_t* object, uint8_t skin);
