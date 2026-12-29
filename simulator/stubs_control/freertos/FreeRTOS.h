#pragma once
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
#define ESP_ERROR_CHECK(result) ((void)(result))
#define tskIDLE_PRIORITY 0
#define xTaskCreatePinnedToCore(task, name, stack, arg, priority, handle, core) ((void)(task))

void vTaskDelay(uint32_t ticks);
uint32_t xTaskGetTickCount(void);
SemaphoreHandle_t xSemaphoreCreateMutex(void);
int xSemaphoreTake(SemaphoreHandle_t mutex, uint32_t ticks);
void xSemaphoreGive(SemaphoreHandle_t mutex);

// A sender that waits for a full queue lets the control task work, one that doesn't loses its message
QueueHandle_t xQueueCreate(uint32_t length, uint32_t size);
int xQueueSend(QueueHandle_t queue, const void* item, uint32_t ticks);
int xQueueReceive(QueueHandle_t queue, void* item, uint32_t ticks);
void esp_restart(void);
