#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
typedef void* cdc_acm_dev_hdl_t;
typedef bool (*cdc_acm_data_callback_t)(const uint8_t* data, size_t length, void* arg);
typedef struct
{
    uint32_t connection_timeout_ms;
    size_t out_buffer_size;
    size_t in_buffer_size;
    void* user_arg;
    void* event_cb;
    cdc_acm_data_callback_t data_cb;
} cdc_acm_host_device_config_t;
typedef struct { uint32_t dwDTERate; uint8_t bCharFormat; uint8_t bParityType; uint8_t bDataBits; } cdc_acm_line_coding_t;
esp_err_t cdc_acm_host_install(const void* config);
esp_err_t cdc_acm_host_uninstall(void);
esp_err_t cdc_acm_host_open(uint16_t vid, uint16_t pid, uint8_t interface, const cdc_acm_host_device_config_t* config, cdc_acm_dev_hdl_t* device);
esp_err_t cdc_acm_host_close(cdc_acm_dev_hdl_t device);
esp_err_t cdc_acm_host_line_coding_get(cdc_acm_dev_hdl_t device, cdc_acm_line_coding_t* coding);
esp_err_t cdc_acm_host_line_coding_set(cdc_acm_dev_hdl_t device, const cdc_acm_line_coding_t* coding);
esp_err_t cdc_acm_host_set_control_line_state(cdc_acm_dev_hdl_t device, bool dtr, bool rts);
esp_err_t cdc_acm_host_data_tx_blocking(cdc_acm_dev_hdl_t device, const uint8_t* data, size_t length, uint32_t timeout_ms);
