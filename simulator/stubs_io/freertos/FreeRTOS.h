#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

typedef uint32_t TickType_t;
typedef void* SemaphoreHandle_t;
#define pdTRUE 1
#define pdMS_TO_TICKS(ms) (ms)
#define ESP_ERR_INVALID_ARG 0x102
// also needed when a chip is added
#define ESP_ERROR_CHECK(result) ((void)(result))
#define esp_rom_delay_us(us) ((void)(us))
#define vTaskDelay(ticks) ((void)(ticks))

int xSemaphoreTake(SemaphoreHandle_t mutex, uint32_t ticks);
void xSemaphoreGive(SemaphoreHandle_t mutex);
