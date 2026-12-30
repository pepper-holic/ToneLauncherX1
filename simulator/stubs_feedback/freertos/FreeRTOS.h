#pragma once
#include "../../stubs_control/freertos/FreeRTOS.h"

typedef uint32_t TickType_t;
#define portMAX_DELAY 0xFFFFFFFF
#define ESP_ERR_INVALID_STATE 0x103
#define ESP_LOGV(tag, ...) ((void)(tag))
#define xTaskCreate(task, name, stack, arg, priority, handle) ((void)(task), pdPASS)
void vQueueDelete(QueueHandle_t queue);
