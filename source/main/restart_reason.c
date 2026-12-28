#include "esp_system.h"
#include "restart_reason.h"

tRestartReason restart_reason_get(void)
{
    switch (esp_reset_reason())
    {
        case ESP_RST_BROWNOUT:
        case ESP_RST_PWR_GLITCH:
            return RESTART_POWER;

        case ESP_RST_PANIC:
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
        case ESP_RST_CPU_LOCKUP:
            return RESTART_ERROR;

        default:
            return RESTART_NORMAL;
    }
}

uint8_t restart_reason_get_code(void)
{
    return (uint8_t)esp_reset_reason();
}
