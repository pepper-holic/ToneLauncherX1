#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_heap_caps.h"

typedef int portMUX_TYPE;
typedef void* QueueHandle_t;
typedef void* SemaphoreHandle_t;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(mux) ((void)(mux))
#define portEXIT_CRITICAL(mux) ((void)(mux))
#define pdTRUE 1
#define pdPASS 1
#define pdMS_TO_TICKS(ms) (ms)
#define pdTICKS_TO_MS(ticks) (ticks)
#define vTaskDelay(ticks) ((void)(ticks))
#define ESP_ERROR_CHECK(result) ((void)(result))

uint32_t xTaskGetTickCount(void);

// one thread only: these check that each lock is given back
SemaphoreHandle_t xSemaphoreCreateMutex(void);
int xSemaphoreTake(SemaphoreHandle_t mutex, uint32_t ticks);
void xSemaphoreGive(SemaphoreHandle_t mutex);
void esp_restart(void);
