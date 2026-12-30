// The pedal is taken out and put in again, phones come and go. Exit code 0 on success
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

// the static functions too
#include "../source/main/usb_comms.c"
#include "wifi_access.h"

#define PEDAL       1
#define OTHER_PEDAL 2
#define KEYBOARD    3
#define DEVICES     4
#define MAX_EVENTS  4

struct fake_device
{
    usb_device_desc_t descriptor;
    bool is_plugged;
    bool is_open;
};

typedef struct
{
    int device;
    bool is_plugged;
} tEvent;

typedef struct
{
    tEvent events[MAX_EVENTS];      // all of them are waiting, when the task looks for the first time
    int count;
} tMoment;

static struct fake_device devices[DEVICES] =
{
    [PEDAL] = {{0, IK_MULTIMEDIA_USB_VENDOR, TONEX_ONE_PRODUCT_ID}},
    [OTHER_PEDAL] = {{0, IK_MULTIMEDIA_USB_VENDOR, TONEX_ONE_PRODUCT_ID}},
    [KEYBOARD] = {{3, 1, 1}}
};
static const tMoment* moments;
static int moments_left;
static int starts;
static int open_pedals;
static int most_open_pedals;
static bool is_lost_reported;
static jmp_buf finished;
static int failures;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

void vTaskDelay(uint32_t ticks) {}
SemaphoreHandle_t xSemaphoreCreateBinary(void) { return &devices; }
int xSemaphoreTake(SemaphoreHandle_t mutex, uint32_t ticks) { return pdTRUE; }
void xSemaphoreGive(SemaphoreHandle_t mutex) {}
QueueHandle_t xQueueCreate(uint32_t length, uint32_t size) { return &devices; }
int xQueueSend(QueueHandle_t queue, const void* item, uint32_t ticks) { return pdPASS; }

const usb_intf_desc_t* usb_parse_interface_descriptor(const usb_config_desc_t* config, uint8_t number, uint8_t alternate, int* offset) { return NULL; }
esp_err_t usb_host_client_register(const usb_host_client_config_t* config, usb_host_client_handle_t* client) { return ESP_OK; }
esp_err_t usb_host_interface_release(usb_host_client_handle_t client, usb_device_handle_t device, uint8_t interface) { return ESP_OK; }

esp_err_t usb_host_client_handle_events(usb_host_client_handle_t client, uint32_t ticks)
{
    if (moments_left == 0)
    {
        longjmp(finished, 1);
    }
    for (int index = 0; index < moments->count; index++)
    {
        const tEvent* event = &moments->events[index];
        usb_host_client_event_msg_t message = {.event = event->is_plugged ? USB_HOST_CLIENT_EVENT_NEW_DEV : USB_HOST_CLIENT_EVENT_DEV_GONE};

        devices[event->device].is_plugged = event->is_plugged;
        message.new_dev.address = (uint8_t)event->device;
        message.dev_gone.dev_hdl = &devices[event->device];
        client_event_cb(&message, NULL);
    }
    moments++;
    moments_left--;
    return ESP_OK;
}

esp_err_t usb_host_device_open(usb_host_client_handle_t client, uint8_t address, usb_device_handle_t* device)
{
    if (!devices[address].is_plugged)
    {
        return ESP_FAIL;
    }
    devices[address].is_open = true;
    *device = &devices[address];
    return ESP_OK;
}

esp_err_t usb_host_device_close(usb_host_client_handle_t client, usb_device_handle_t device)
{
    device->is_open = false;
    return ESP_OK;
}

esp_err_t usb_host_get_device_descriptor(usb_device_handle_t device, const usb_device_desc_t** descriptor)
{
    *descriptor = &device->descriptor;
    return ESP_OK;
}

esp_err_t usb_host_get_active_config_descriptor(usb_device_handle_t device, const usb_config_desc_t** config)
{
    static const usb_config_desc_t none;
    *config = &none;
    return ESP_OK;
}

void usb_tonex_one_init(class_driver_t* driver)
{
    starts++;
    open_pedals++;
    most_open_pedals = (open_pedals > most_open_pedals) ? open_pedals : most_open_pedals;
}
void usb_tonex_one_deinit(void) { open_pedals--; }
void usb_tonex_one_handle(class_driver_t* driver) {}
void usb_midi_device_init(class_driver_t* driver, uint16_t vendor, uint16_t product, uint16_t interface) {}
void usb_midi_device_deinit(void) {}
void tonex_common_preallocate_memory(void) {}
void control_set_usb_status(uint32_t status) { is_lost_reported = status == 0; }
void control_set_usb_hub_status(uint32_t status) {}
void control_reset_sync_complete(void) {}
void midi_feedback_mark_parameter_source(midi_feedback_source_t source, uint16_t param, float value) {}
void midi_feedback_clear_parameter_source(midi_feedback_source_t source, uint16_t param, float value) {}
void midi_feedback_queue_parameter(midi_feedback_source_t source, uint16_t param, float value) {}
void event_log_add(uint8_t event, uint16_t detail) {}

static void run_usb(const tMoment* script, int count)
{
    memset(slots, 0, sizeof(slots));
    addr_q_n = 0;
    AmpModellerType = AMP_MODELLER_NONE;
    for (int index = 0; index < DEVICES; index++)
    {
        devices[index].is_plugged = false;
        devices[index].is_open = false;
    }
    starts = open_pedals = most_open_pedals = 0;
    is_lost_reported = false;
    moments = script;
    moments_left = count;
    if (setjmp(finished) == 0)
    {
        class_driver_task(NULL);
    }
}

static void test_pedal(void)
{
    static const tMoment Slow[] = {{{{PEDAL, true}}, 1}, {{{PEDAL, false}}, 1}, {{{PEDAL, true}}, 1}};
    run_usb(Slow, 2);
    check((open_pedals == 0) && !devices[PEDAL].is_open && is_lost_reported, "a pedal that is gone is closed");
    run_usb(Slow, 3);
    check((starts == 2) && (open_pedals == 1), "it starts again when it is back");

    // the task was busy, so it hears of both at once
    static const tMoment Quick[] = {{{{PEDAL, true}}, 1}, {{{PEDAL, false}, {OTHER_PEDAL, true}}, 2}};
    run_usb(Quick, 2);
    check((most_open_pedals == 1) && (open_pedals == 1), "the old connection is closed before the new one starts");
    check(!devices[PEDAL].is_open && devices[OTHER_PEDAL].is_open, "the new one stays open");

    static const tMoment Two[] = {{{{PEDAL, true}}, 1}, {{{OTHER_PEDAL, true}}, 1}, {{{OTHER_PEDAL, false}}, 1}};
    run_usb(Two, 3);
    check((most_open_pedals == 1) && (open_pedals == 1) && devices[PEDAL].is_open && !devices[OTHER_PEDAL].is_open, "a second pedal doesn't disturb the first");

    static const tMoment Lost[] = {{{{PEDAL, true}, {PEDAL, false}, {KEYBOARD, true}}, 3}, {{{PEDAL, true}}, 1}};
    run_usb(Lost, 2);
    check((open_pedals == 1) && !devices[KEYBOARD].is_open, "other devices and a loose plug don't stop it");
}

static void test_wifi(void)
{
    tWifiAccess access = {0};

    check(!wifi_access_should_stop(&access, WIFI_ACCESS_TIME_MS - 1) && wifi_access_should_stop(&access, WIFI_ACCESS_TIME_MS), "the WiFi stops after a minute without a phone");
    check(!wifi_access_should_stop(&access, WIFI_ACCESS_TIME_MS + 1), "only once");

    access = (tWifiAccess){0};
    wifi_access_joined(&access, 1);
    check(!wifi_access_should_stop(&access, 5 * WIFI_ACCESS_TIME_MS), "it stays on while a phone is there");
    wifi_access_joined(&access, 2);
    wifi_access_left(&access, 1);
    check(wifi_access_has_clients(&access) && !wifi_access_should_stop(&access, 1000), "one of two leaves: the other can go on");
    wifi_access_left(&access, 2);
    check(!wifi_access_has_clients(&access) && wifi_access_should_stop(&access, 2000), "it stops when the last one leaves");
    check(!wifi_access_should_stop(&access, WIFI_ACCESS_TIME_MS), "and not again after the minute");

    access = (tWifiAccess){0};
    wifi_access_joined(&access, 3);
    wifi_access_joined(&access, 3);
    wifi_access_left(&access, 3);
    wifi_access_left(&access, 3);
    check(!wifi_access_has_clients(&access), "the same phone twice counts once");
    wifi_access_joined(&access, 200);
    check(!wifi_access_has_clients(&access), "a number that can't be is ignored");
}

int main(void)
{
    test_pedal();
    test_wifi();
    printf("%s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
