#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "memory_status.h"

// these are never deleted
static const char* const TASKS[] = {"CTRL", "Dsp", "FOOT", "MIDIFB", "MIDIS", "daemon", "class", "WIFI", "httpd", "BTC_TASK", "BTU_TASK", "sys_evt", "esp_timer"};

void memory_status_get(tMemoryStatus* status)
{
    *status = (tMemoryStatus)
    {
        .internal_least = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        .internal_block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        .external_least = heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM),
        .stack_least = UINT32_MAX
    };

    for (uint8_t index = 0; index < sizeof(TASKS) / sizeof(TASKS[0]); index++)
    {
        TaskHandle_t task = xTaskGetHandle(TASKS[index]);
        uint32_t least = (task != NULL) ? uxTaskGetStackHighWaterMark(task) : UINT32_MAX;

        if (least < status->stack_least)
        {
            status->stack_least = least;
            snprintf(status->task, sizeof(status->task), "%s", TASKS[index]);
        }
    }
}
