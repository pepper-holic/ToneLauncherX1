#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_attr.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "dirty_areas.h"
#include "display_flush.h"

#define BUFFERS             2
#define FRAME_TIMEOUT_MS    100         // a frame takes about 30 ms

static const char* TAG = "app_display_flush";

static esp_lcd_panel_handle_t lcd = NULL;
static lv_color_t* buffers[BUFFERS];
static uint16_t lcd_width;
static uint16_t lcd_height;
static uint8_t hidden = 1;              // the buffer to draw in
static bool is_drawing = false;
static bool is_waiting = false;         // the panel can still read from the hidden buffer
static tDirtyAreas shown_areas;         // newer in the buffer that is shown
static tDirtyAreas drawn_areas;
static SemaphoreHandle_t frame_sent;

esp_err_t display_flush_init(esp_lcd_panel_handle_t panel, uint16_t width, uint16_t height)
{
    frame_sent = xSemaphoreCreateBinary();
    if (frame_sent == NULL)
    {
        return ESP_ERR_NO_MEM;
    }
    esp_err_t err = esp_lcd_rgb_panel_get_frame_buffer(panel, BUFFERS, (void**)&buffers[0], (void**)&buffers[1]);
    lcd = panel;
    lcd_width = width;
    lcd_height = height;
    return err;
}

IRAM_ATTR bool display_flush_frame_sent(esp_lcd_panel_handle_t panel, const esp_lcd_rgb_panel_event_data_t* event_data, void* user_data)
{
    BaseType_t is_task_woken = pdFALSE;

    if (frame_sent != NULL)
    {
        xSemaphoreGiveFromISR(frame_sent, &is_task_woken);
    }
    return is_task_woken == pdTRUE;
}

static void copy_from_shown(const tScreenArea* area)
{
    size_t length = (area->x2 - area->x1 + 1) * sizeof(lv_color_t);

    for (int32_t y = area->y1; y <= area->y2; y++)
    {
        size_t offset = y * lcd_width + area->x1;
        memcpy((void*)&buffers[hidden][offset], (const void*)&buffers[1 - hidden][offset], length);
    }
}

// all of the areas that LVGL is drawing now are new, there is no need to copy these
static bool is_drawn_again(const lv_disp_t* display, const tScreenArea* area)
{
    bool is_turned = display->driver->rotated == LV_DISP_ROT_180;

    for (uint16_t index = 0; index < display->inv_p; index++)
    {
        const lv_area_t* next = &display->inv_areas[index];
        tScreenArea drawn = {next->x1, next->y1, next->x2, next->y2};

        if (is_turned)
        {
            drawn = (tScreenArea){lcd_width - 1 - next->x2, lcd_height - 1 - next->y2, lcd_width - 1 - next->x1, lcd_height - 1 - next->y1};
        }
        if (!display->inv_area_joined[index] && dirty_areas_is_inside(area, &drawn))
        {
            return true;
        }
    }
    return false;
}

static void start_frame(void)
{
    const lv_disp_t* display = _lv_refr_get_disp_refreshing();

    if (is_waiting && (xSemaphoreTake(frame_sent, pdMS_TO_TICKS(FRAME_TIMEOUT_MS)) != pdTRUE))
    {
        ESP_LOGW(TAG, "No frame sent");
    }
    is_waiting = false;

    for (uint8_t index = 0; index < shown_areas.count; index++)
    {
        if (!is_drawn_again(display, &shown_areas.areas[index]))
        {
            copy_from_shown(&shown_areas.areas[index]);
        }
    }
    dirty_areas_clear(&drawn_areas);
    is_drawing = true;
}

static void show_frame(void)
{
    // a part of a buffer of the panel isn't copied, it makes the whole buffer the next one to be sent
    esp_lcd_panel_draw_bitmap(lcd, 0, 0, lcd_width, lcd_height, buffers[hidden]);

    // after that, so that a frame that was sent before doesn't count
    xSemaphoreTake(frame_sent, 0);
    is_waiting = true;
    hidden = 1 - hidden;
    shown_areas = drawn_areas;
    is_drawing = false;
}

void display_flush(lv_disp_drv_t* driver, const lv_area_t* area, lv_color_t* pixels)
{
    tScreenArea drawn = {area->x1, area->y1, area->x2, area->y2};
    size_t width = area->x2 - area->x1 + 1;

    if (!is_drawing)
    {
        start_frame();
    }
    for (int32_t y = area->y1; y <= area->y2; y++)
    {
        memcpy((void*)&buffers[hidden][y * lcd_width + area->x1], (const void*)&pixels[(y - area->y1) * width], width * sizeof(lv_color_t));
    }
    dirty_areas_add(&drawn_areas, &drawn);

    if (lv_disp_flush_is_last(driver))
    {
        show_frame();
    }
    lv_disp_flush_ready(driver);
}
