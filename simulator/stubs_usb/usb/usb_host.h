#pragma once
#include <stdint.h>
#include "esp_err.h"
typedef void* usb_host_client_handle_t;
typedef void* usb_device_handle_t;
typedef struct { uint16_t wTotalLength; } usb_config_desc_t;
typedef struct { uint8_t bDescriptorType; } usb_standard_desc_t;
typedef struct { uint8_t bEndpointAddress; uint16_t wMaxPacketSize; } usb_ep_desc_t;
#define USB_B_DESCRIPTOR_TYPE_ENDPOINT 5
#define usb_parse_next_descriptor(desc, length, offset) NULL
#define USB_DESC_ATTR
esp_err_t usb_host_get_active_config_descriptor(usb_device_handle_t device, const usb_config_desc_t** config);
