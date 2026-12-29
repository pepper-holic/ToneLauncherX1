// Frames of random areas on a panel that sends its buffer line by line, like the real one
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dirty_areas.h"
#include "display_flush.h"
#include "esp_lcd_panel_ops.h"
#include "freertos/semphr.h"

#define WIDTH       80
#define HEIGHT      48
#define STRIP       5           // lines of the draw buffer
#define FRAMES      4000

static lv_color_t panel_buffers[2][HEIGHT][WIDTH];
static lv_color_t wanted[HEIGHT][WIDTH];
static lv_color_t drawing[STRIP * WIDTH];
static uint8_t next_buffer = 0;
static uint8_t sent_buffer = 0;     // what the panel reads until the end of its frame
static int semaphore = 0;
static bool is_last = false;
static bool is_panel_stopped = false;
static int waits = 0;
static int timeouts = 0;
static int failures = 0;
static lv_disp_t display;
static lv_disp_drv_t driver;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

SemaphoreHandle_t xSemaphoreCreateBinary(void)
{
    return &semaphore;
}

BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t handle, BaseType_t* is_task_woken)
{
    *handle = 1;
    return pdTRUE;
}

static void end_panel_frame(void)
{
    sent_buffer = next_buffer;
    display_flush_frame_sent(NULL, NULL, NULL);
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t handle, uint32_t ticks)
{
    if ((*handle == 0) && (ticks > 0))
    {
        waits++;
        if (is_panel_stopped)
        {
            timeouts++;
            return pdFALSE;
        }
        end_panel_frame();
    }
    int taken = *handle;
    *handle = 0;
    return taken ? pdTRUE : pdFALSE;
}

esp_err_t esp_lcd_rgb_panel_get_frame_buffer(esp_lcd_panel_handle_t panel, uint32_t count, void** first, ...)
{
    va_list others;

    va_start(others, first);
    *first = panel_buffers[0];
    *va_arg(others, void**) = panel_buffers[1];
    va_end(others);
    return ESP_OK;
}

esp_err_t esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t panel, int x1, int y1, int x2, int y2, const void* pixels)
{
    next_buffer = (pixels == (const void*)panel_buffers[1]) ? 1 : 0;
    return ESP_OK;
}

lv_disp_t* _lv_refr_get_disp_refreshing(void)
{
    return &display;
}

bool lv_disp_flush_is_last(lv_disp_drv_t* disp_drv)
{
    return is_last;
}

void lv_disp_flush_ready(lv_disp_drv_t* disp_drv)
{
}

static lv_area_t get_random_area(void)
{
    lv_coord_t x = (lv_coord_t)(rand() % WIDTH);
    lv_coord_t y = (lv_coord_t)(rand() % HEIGHT);

    return (lv_area_t){x, y, (lv_coord_t)(x + rand() % (WIDTH - x)), (lv_coord_t)(y + rand() % (HEIGHT - y))};
}

static lv_area_t get_turned(lv_area_t area)
{
    return (lv_area_t){WIDTH - 1 - area.x2, HEIGHT - 1 - area.y2, WIDTH - 1 - area.x1, HEIGHT - 1 - area.y1};
}

// the strips of one area, like LVGL sends them. Returns false if the panel was reading from the buffer
static bool draw_area(lv_area_t area, bool is_last_area)
{
    bool is_hidden = true;

    for (lv_coord_t y = area.y1; y <= area.y2; y += STRIP)
    {
        lv_area_t strip = {area.x1, y, area.x2, LV_MIN(y + STRIP - 1, area.y2)};
        is_last = is_last_area && (strip.y2 == area.y2);
        if (driver.rotated == LV_DISP_ROT_180)
        {
            strip = get_turned(strip);
        }

        size_t count = 0;
        for (lv_coord_t line = strip.y1; line <= strip.y2; line++)
        {
            for (lv_coord_t x = strip.x1; x <= strip.x2; x++)
            {
                wanted[line][x].full = (uint16_t)rand();
                drawing[count++] = wanted[line][x];
            }
        }

        static lv_color_t before[HEIGHT][WIDTH];
        uint8_t reading = sent_buffer;
        memcpy(before, panel_buffers[reading], sizeof(before));
        display_flush(&driver, &strip, drawing);
        // while it waited, the panel can have changed to the other one
        is_hidden &= memcmp(before, panel_buffers[reading], sizeof(before)) == 0 || (reading != sent_buffer);

        if (!is_panel_stopped && (rand() % 6 == 0))
        {
            end_panel_frame();
        }
    }
    return is_hidden;
}

static void test_frames(lv_disp_rot_t rotated, const char* name)
{
    bool is_same = true;
    bool is_hidden = true;
    lv_area_t last = {0, 0, WIDTH - 1, HEIGHT - 1};

    driver.rotated = rotated;
    for (int frame = 0; frame < FRAMES; frame++)
    {
        display.inv_p = (uint16_t)(1 + rand() % LV_INV_BUF_SIZE);
        for (uint16_t index = 0; index < display.inv_p; index++)
        {
            // the first frame is the whole screen, and some areas are drawn again and again like a list
            display.inv_areas[index] = (rand() % 3 == 0) ? last : get_random_area();
            display.inv_area_joined[index] = (index + 1 < display.inv_p) && (rand() % 4 == 0);
        }
        if (frame == 0)
        {
            display.inv_p = 1;
            display.inv_areas[0] = last;
            display.inv_area_joined[0] = 0;
        }
        last = display.inv_areas[display.inv_p - 1];

        for (uint16_t index = 0; index < display.inv_p; index++)
        {
            if (!display.inv_area_joined[index])
            {
                is_hidden &= draw_area(display.inv_areas[index], index + 1 == display.inv_p);
            }
        }
        is_same &= memcmp(wanted, panel_buffers[next_buffer], sizeof(wanted)) == 0;
    }
    check(is_same, name);
    check(is_hidden, "nothing is drawn where the panel reads");
}

static void test_areas(void)
{
    tDirtyAreas dirty;
    dirty_areas_clear(&dirty);
    dirty_areas_add(&dirty, &(tScreenArea){10, 0, 20, 11});
    dirty_areas_add(&dirty, &(tScreenArea){10, 12, 20, 15});
    check((dirty.count == 1) && (dirty.areas[0].y1 == 0) && (dirty.areas[0].y2 == 15), "the strips of an area become one");
    dirty_areas_add(&dirty, &(tScreenArea){11, 16, 20, 17});
    check(dirty.count == 2, "another area stays apart");
    for (int16_t index = 0; index < 2 * DIRTY_AREAS_MAX; index++)
    {
        dirty_areas_add(&dirty, &(tScreenArea){index, (int16_t)(3 * index), index, (int16_t)(3 * index)});
    }
    check((dirty.count == DIRTY_AREAS_MAX) && (dirty.areas[DIRTY_AREAS_MAX - 1].x2 == 2 * DIRTY_AREAS_MAX - 1), "too many areas are put together");
}

int main(void)
{
    srand(7);
    display.driver = &driver;
    test_areas();
    check(display_flush_init(NULL, WIDTH, HEIGHT) == ESP_OK, "it starts");
    test_frames(LV_DISP_ROT_NONE, "each frame is complete");
    test_frames(LV_DISP_ROT_180, "each frame is complete on a turned screen");
    check((waits > 0) && (timeouts == 0), "it waits for the panel");
    is_panel_stopped = true;
    display.inv_p = 1;
    display.inv_areas[0] = (lv_area_t){0, 0, 9, 9};
    display.inv_area_joined[0] = 0;
    semaphore = 0;
    draw_area(display.inv_areas[0], true);
    draw_area(display.inv_areas[0], true);
    check(timeouts > 0, "a panel that has stopped doesn't block the screen");
    return failures;
}
