#pragma once
#include "../../stubs_control/freertos/FreeRTOS.h"
typedef void* TaskHandle_t;
SemaphoreHandle_t xSemaphoreCreateBinary(void);
#define portMAX_DELAY 0xFFFFFFFF
