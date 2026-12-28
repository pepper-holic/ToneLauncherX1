#pragma once
// What the window and the tests share: the picture, the finger and the clock
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

#define WIDTH       800
#define HEIGHT      480
#define STEP_MS     5

typedef struct
{
    BITMAPINFOHEADER header;
    DWORD masks[3];
} tBitmapInfo565;

extern lv_color_t sim_framebuffer[WIDTH * HEIGHT];
extern tBitmapInfo565 sim_bitmap_info;
extern lv_point_t sim_pointer;
extern bool sim_is_pressed;
extern uint32_t sim_test_time;
