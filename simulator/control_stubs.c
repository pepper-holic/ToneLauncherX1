// What control.c and the footswitches need around them
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "driver/i2c_master.h"
#include "control.h"
#include "usb_comms.h"
#include "tonex_params.h"
#include "wifi_config.h"
#include "midi_control.h"
#include "display.h"
#include "display_performance.h"
#include "restart_reason.h"
#include "memory_status.h"
#include "esp_app_desc.h"
#include "SX1509.h"
#include "CH422G.h"
#include "main.h"
#include "control_stubs.h"


tFakeSystem fake_system;

static struct
{
    uint8_t* items;
    uint32_t length;
    uint32_t size;
    uint32_t count;
} queue;

void vTaskDelay(uint32_t ticks) { fake_system.time_ms += ticks; }
uint32_t xTaskGetTickCount(void) { return fake_system.time_ms; }
void esp_restart(void) { fake_system.restarts++; }

SemaphoreHandle_t xSemaphoreCreateMutex(void) { return &fake_system; }
int xSemaphoreTake(SemaphoreHandle_t mutex, uint32_t ticks)
{
    fake_system.lock_errors += fake_system.locks != 0;
    if (fake_system.is_locked)
    {
        return 0;
    }
    fake_system.locks++;
    return pdTRUE;
}
void xSemaphoreGive(SemaphoreHandle_t mutex)
{
    fake_system.locks--;
    fake_system.lock_errors += fake_system.locks != 0;
}

QueueHandle_t xQueueCreate(uint32_t length, uint32_t size)
{
    free(queue.items);
    queue.items = calloc(length, size);
    queue.length = length;
    queue.size = size;
    queue.count = 0;
    return &queue;
}
int xQueueReceive(QueueHandle_t handle, void* item, uint32_t ticks)
{
    if (queue.count == 0)
    {
        return 0;
    }
    memcpy(item, queue.items, queue.size);
    queue.count--;
    memmove(queue.items, &queue.items[queue.size], queue.count * queue.size);
    return pdPASS;
}
int xQueueSend(QueueHandle_t handle, const void* item, uint32_t ticks)
{
    if ((queue.count == queue.length) && (ticks > 0))
    {
        control_step();         // there is room again as soon as one message is taken out
    }
    if (queue.count == queue.length)
    {
        fake_system.lost_messages++;
        return 0;
    }
    memcpy(&queue.items[queue.count++ * queue.size], item, queue.size);
    return pdPASS;
}

uint8_t usb_get_max_presets_for_connected_modeller(void) { return 20; }
uint8_t usb_get_first_preset_index_for_connected_modeller(void) { return 1; }
uint8_t usb_get_connected_modeller_type(void) { return AMP_MODELLER_TONEX_ONE; }
void usb_set_preset(uint32_t preset) { fake_system.preset = (uint16_t)preset; fake_system.preset_requests++; }
void usb_set_ab_slots(uint32_t a, uint32_t b) { fake_system.ab_slots = (uint16_t)((a << 8) | b); }
void usb_load_preset_to_slot_a(uint32_t preset) {}
void usb_load_preset_to_slot_b(uint32_t preset) {}
void usb_save_preset(void) {}
void usb_request_song(uint16_t preset, uint8_t scene, uint8_t bpm, uint8_t boost)
{
    fake_system.song_preset = preset;
    fake_system.song_scene = scene;
    fake_system.song_bpm = bpm;
    fake_system.song_boost = boost;
    fake_system.songs++;
}
void usb_request_scene(uint16_t preset, uint8_t scene) { fake_system.scene = scene; }
void usb_modify_parameter(uint16_t index, float value)
{
    tModellerParameter* params;
    float min;
    float max;

    fake_system.param = index;
    fake_system.value = value;
    fake_system.param_changes++;
    if (tonex_params_get_min_max(index, &min, &max) != ESP_OK)
    {
        fake_system.bad_values++;
        return;
    }
    fake_system.bad_values += !((value >= min) && (value <= max));
    if (tonex_params_get_locked_access(&params) == ESP_OK)
    {
        params[index].Value = value;
        tonex_params_release_locked_access();
    }
}
void usb_modify_parameter_from_source(uint16_t index, float value, midi_feedback_source_t source) { usb_modify_parameter(index, value); }

void midi_delete_bluetooth_bonds(void) { fake_system.bonds_deleted++; }
void midi_feedback_request_snapshot(void) {}
void midi_feedback_clear_pending_sources(void) {}
void midi_feedback_mark_parameter_source(midi_feedback_source_t source, uint16_t param, float value) {}
void midi_feedback_queue_parameter(midi_feedback_source_t source, uint16_t param, float value) {}
void midi_feedback_parameter_changed(uint16_t param, float value) {}
tRestartReason restart_reason_get(void) { return RESTART_NORMAL; }
uint8_t restart_reason_get_code(void) { return 0; }
char* esp_app_get_elf_sha256_str(void) { return "123456789"; }
const esp_app_desc_t* esp_app_get_description(void) { static const esp_app_desc_t app = {"0.2.0"}; return &app; }
void memory_status_get(tMemoryStatus* status) { *status = (tMemoryStatus){50000, 30000, 2000000, 900, "Dsp"}; }
const char* ui_text(const char* text) { return text; }
bool display_performance_is_open(void) { return fake_system.is_performance; }

void UI_SetUSBStatus(uint8_t state) {}
void UI_SetBTStatus(uint8_t state) {}
void UI_SetWiFiStatus(uint8_t state) {}
void UI_SetUSBHubStatus(uint8_t state) {}
void UI_SetPresetLabel(uint16_t index, char* name) { fake_system.label = index; }
void UI_SetBankIndex(uint16_t index) { fake_system.bank = index; }
void UI_SetAmpSkin(uint16_t index) {}
void UI_SetPresetDescription(char* text) { snprintf(fake_system.description, sizeof(fake_system.description), "%s", text); }
void UI_RefreshParameterValues(void) {}
void UI_ShowToast(char* text) { snprintf(fake_system.toast, sizeof(fake_system.toast), "%s", text); }

uint8_t SX1509_IsAddressValid(uint32_t address)
{
    return (address == SX1509_ADDRESS_3E) || (address == SX1509_ADDRESS_3F) || (address == SX1509_ADDRESS_70) || (address == SX1509_ADDRESS_71);
}
esp_err_t SX1509_Init(i2c_master_bus_handle_t bus, SemaphoreHandle_t mutex, uint8_t address) { return ESP_OK; }
esp_err_t SX1509_gpioMode(uint8_t pin, uint8_t mode) { return ESP_OK; }
esp_err_t SX1509_digitalRead(uint8_t pin, uint8_t* value) { *value = ((fake_system.switches >> pin) & 1) == 0; return (pin < 16) ? ESP_OK : ESP_FAIL; }
esp_err_t SX1509_getPinValues(uint16_t* values) { *values = (uint16_t)~fake_system.switches; return ESP_OK; }
esp_err_t CH422G_read_input(uint8_t pin, uint8_t* value)
{
    if (fake_system.failed_inputs & (1 << pin))
    {
        return ESP_FAIL;
    }
    *value = ((fake_system.onboard >> pin) & 1) == 0;
    return ESP_OK;
}
esp_err_t CH422G_read_all_input(uint16_t* values) { *values = 0; return ESP_OK; }

int fake_heap_blocks;

void* fake_heap_calloc(size_t count, size_t size)
{
    void* data = calloc(count, size);

    fake_heap_blocks += (data != NULL) ? 1 : 0;
    return data;
}

void fake_heap_free(void* data)
{
    fake_heap_blocks -= (data != NULL) ? 1 : 0;
    free(data);
}
