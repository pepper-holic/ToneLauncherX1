#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
typedef struct fake_client* usb_host_client_handle_t;
typedef struct fake_device* usb_device_handle_t;
typedef struct { uint8_t bDeviceClass; uint16_t idVendor; uint16_t idProduct; } usb_device_desc_t;
typedef struct { uint8_t bNumInterfaces; } usb_config_desc_t;
typedef struct { uint8_t bInterfaceClass; uint8_t bInterfaceSubClass; } usb_intf_desc_t;
typedef enum { USB_HOST_CLIENT_EVENT_NEW_DEV, USB_HOST_CLIENT_EVENT_DEV_GONE } usb_host_client_event_t;
typedef struct
{
    usb_host_client_event_t event;
    struct { uint8_t address; } new_dev;
    struct { usb_device_handle_t dev_hdl; } dev_gone;
} usb_host_client_event_msg_t;
typedef struct
{
    bool is_synchronous;
    int max_num_event_msg;
    struct { void (*client_event_callback)(const usb_host_client_event_msg_t* message, void* arg); void* callback_arg; } async;
} usb_host_client_config_t;
typedef struct { bool skip_phy_setup; int intr_flags; } usb_host_config_t;
#define USB_CLASS_AUDIO 1
#define ESP_INTR_FLAG_LEVEL2 0
#define USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS 1
#define USB_HOST_LIB_EVENT_FLAGS_ALL_FREE 2
#define usb_host_install(config) ((void)(config), ESP_OK)
#define usb_host_lib_handle_events(ticks, flags) (*(flags) = 0, ESP_OK)
#define usb_host_client_deregister(client) ((void)(client))
const usb_intf_desc_t* usb_parse_interface_descriptor(const usb_config_desc_t* config, uint8_t number, uint8_t alternate, int* offset);
esp_err_t usb_host_client_register(const usb_host_client_config_t* config, usb_host_client_handle_t* client);
esp_err_t usb_host_client_handle_events(usb_host_client_handle_t client, uint32_t ticks);
esp_err_t usb_host_device_open(usb_host_client_handle_t client, uint8_t address, usb_device_handle_t* device);
esp_err_t usb_host_device_close(usb_host_client_handle_t client, usb_device_handle_t device);
esp_err_t usb_host_interface_release(usb_host_client_handle_t client, usb_device_handle_t device, uint8_t interface);
esp_err_t usb_host_get_device_descriptor(usb_device_handle_t device, const usb_device_desc_t** descriptor);
esp_err_t usb_host_get_active_config_descriptor(usb_device_handle_t device, const usb_config_desc_t** config);
