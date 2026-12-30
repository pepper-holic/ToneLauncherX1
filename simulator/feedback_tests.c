// What a MIDI controller hears back about the values of the pedal. Exit code 0 on success
#include <stdio.h>
#include <string.h>

// the static functions too
#include "../source/main/midi_feedback.c"

#define QUEUE_ROOM  64

typedef struct
{
    int count;
    uint8_t channel;
    uint8_t cc;
    uint8_t value;
    int sysex_count;
    uint8_t sysex[100];
    uint16_t sysex_length;
} tOutput;

static tOutput wired;
static tOutput usb;
static tOutput bluetooth;
static midi_feedback_source_t bluetooth_source;
static midi_feedback_event_t waiting[QUEUE_ROOM];
static uint32_t waiting_count;
static uint32_t now;
static uint32_t is_enabled = 1;
static uint32_t midi_channel = 1;
static uint8_t is_complete = 1;
static const char* name = "CLEAN";
static int failures;

static void check(bool passed, const char* text)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", text);
    failures += passed ? 0 : 1;
}

void vTaskDelay(uint32_t ticks) { now += ticks; }
uint32_t xTaskGetTickCount(void) { return now; }
void vQueueDelete(QueueHandle_t queue) {}
SemaphoreHandle_t xSemaphoreCreateMutex(void) { return &now; }
int xSemaphoreTake(SemaphoreHandle_t mutex, uint32_t ticks) { return pdTRUE; }
void xSemaphoreGive(SemaphoreHandle_t mutex) {}
QueueHandle_t xQueueCreate(uint32_t length, uint32_t size) { return waiting; }
int xQueueReceive(QueueHandle_t queue, void* item, uint32_t ticks) { return 0; }
int xQueueSend(QueueHandle_t queue, const void* item, uint32_t ticks)
{
    if (waiting_count == QUEUE_ROOM)
    {
        return 0;
    }
    waiting[waiting_count++] = *(const midi_feedback_event_t*)item;
    return pdPASS;
}

static esp_err_t add_cc(tOutput* output, uint8_t channel, uint8_t cc, uint8_t value)
{
    output->count++;
    output->channel = channel;
    output->cc = cc;
    output->value = value;
    return ESP_OK;
}
static esp_err_t add_sysex(tOutput* output, const uint8_t* data, uint16_t length)
{
    output->sysex_count++;
    output->sysex_length = length;
    memcpy(output->sysex, data, (length < sizeof(output->sysex)) ? length : sizeof(output->sysex));
    return ESP_OK;
}
esp_err_t midi_serial_send_cc(uint8_t channel, uint8_t cc, uint8_t value) { return add_cc(&wired, channel, cc, value); }
esp_err_t midi_serial_send_sysex(const uint8_t* data, uint16_t length) { return add_sysex(&wired, data, length); }
esp_err_t usb_midi_device_send_cc(uint8_t channel, uint8_t cc, uint8_t value) { return add_cc(&usb, channel, cc, value); }
esp_err_t usb_midi_device_send_sysex(const uint8_t* data, uint16_t length) { return add_sysex(&usb, data, length); }
esp_err_t midi_control_send_cc(uint8_t channel, uint8_t cc, uint8_t value, midi_feedback_source_t source)
{
    bluetooth_source = source;
    return add_cc(&bluetooth, channel, cc, value);
}
esp_err_t midi_control_send_sysex(const uint8_t* data, uint16_t length, midi_feedback_source_t source) { return add_sysex(&bluetooth, data, length); }

uint32_t control_get_config_item_int(uint32_t item) { return (item == CONFIG_ITEM_MIDI_CHANNEL) ? midi_channel : is_enabled; }
uint8_t control_get_sync_complete(void) { return is_complete; }
uint32_t control_get_current_preset_index(void) { return 3; }
uint32_t control_get_current_preset_order_index(void) { return 130; }
void control_get_current_preset_name(char* text) { snprintf(text, MAX_PRESET_NAME_LENGTH, "%s", name); }
esp_err_t control_get_connected_modeller_params_locked_access(tModellerParameter** params) { return tonex_params_get_locked_access(params); }
esp_err_t control_release_connected_modeller_params_locked_access(void) { return tonex_params_release_locked_access(); }
uint8_t usb_get_connected_modeller_type(void) { return AMP_MODELLER_TONEX_ONE; }

// a few of the real ones. 86 is an action, whatever it would change
uint16_t midi_helper_get_param_for_change_num(uint8_t cc, uint8_t first, uint8_t second)
{
    switch (cc)
    {
        case 2: return TONEX_PARAM_DELAY_ENABLE;
        case 23: return TONEX_PARAM_EQ_BASS;
        case 24: return TONEX_PARAM_EQ_BASS;
        case 86: return TONEX_PARAM_EQ_MID;
        case 102: return TONEX_PARAM_MODEL_GAIN;
        default: return TONEX_UNKNOWN;
    }
}

static void clear(void)
{
    memset(&wired, 0, sizeof(wired));
    memset(&usb, 0, sizeof(usb));
    memset(&bluetooth, 0, sizeof(bluetooth));
    waiting_count = 0;
    midi_feedback_clear_pending_sources();
}

static void test_values(void)
{
    clear();
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_DELAY_ENABLE, 1);
    check((wired.count == 1) && (usb.count == 1) && (bluetooth.count == 1) && (wired.cc == 2) && (wired.value == 127), "a switched effect goes to all controllers");
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_DELAY_ENABLE, 0);
    check(usb.value == 0, "off is 0");

    float min;
    float max;
    tonex_params_get_min_max(TONEX_PARAM_EQ_BASS, &min, &max);
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, min);
    bool is_scaled = (usb.cc == 23) && (usb.value == 0);
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, max);
    is_scaled &= usb.value == 127;
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, (min + max) / 2);
    is_scaled &= (usb.value == 63) || (usb.value == 64);
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, max + 100);
    is_scaled &= usb.value == 127;
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, min - 100);
    check(is_scaled && (usb.value == 0), "a knob is 0 to 127, also outside of its range");

    clear();
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_MID, 5);
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_GLOBAL_LAST, 5);
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, 60000, 5);
    check(usb.count == 0, "a preset change is never sent back as a value, and unknown ones neither");

    midi_channel = 16;
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, 5);
    check((usb.count == 0) && (wired.count == 1) && (wired.channel == 15), "not back to the controller that has sent it");
    midi_channel = 0;
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_WIRED, TONEX_PARAM_EQ_BASS, 5);
    check((usb.count == 1) && (wired.count == 1) && (usb.channel == 0), "the same for the wired one, and all channels means the first");
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_BLE_CENTRAL, TONEX_PARAM_EQ_BASS, 5);
    check(bluetooth_source == MIDI_FEEDBACK_SOURCE_BLE_CENTRAL, "Bluetooth is told who it was");
    midi_channel = 1;
}

static void test_echo(void)
{
    clear();
    midi_feedback_mark_parameter_source(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 5);
    check(waiting_count == 0, "the answer of the pedal to a controller isn't a new change");
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 5);
    check(waiting_count == 1, "the next one is");

    clear();
    midi_feedback_mark_parameter_source(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_MID, 5);
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 9);
    check(waiting_count == 2, "another knob or value is a change");

    clear();
    midi_feedback_mark_parameter_source(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, 5);
    now += MIDI_FEEDBACK_PENDING_TIMEOUT_MS;
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 5);
    check(waiting_count == 1, "a late one too");

    clear();
    midi_feedback_mark_parameter_source(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_clear_parameter_source(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 5);
    check(waiting_count == 1, "and one that wasn't sent to the pedal after all");

    clear();
    for (int count = 0; count < 1000; count++)
    {
        midi_feedback_mark_parameter_source(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, (float)(count % 10));
    }
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 9);
    check(waiting_count == 0, "the last of many changes is known");
    for (int count = 0; count < 200; count++)
    {
        midi_feedback_queue_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, 1);
    }
    check(waiting_count == QUEUE_ROOM, "more than fit do no harm");
}

static void test_snapshot(void)
{
    clear();
    midi_feedback_request_snapshot();
    check((waiting_count == 1) && (waiting[0].type == MIDI_FEEDBACK_EVENT_SNAPSHOT), "all values are asked for");
    midi_feedback_send_snapshot();
    check((usb.count == 3) && (wired.count == 3), "each value once, though two numbers change the same");
    bool is_valid = (usb.sysex_count == 1) && (usb.sysex[0] == 0xF0) && (usb.sysex[usb.sysex_length - 1] == 0xF7)
        && (usb.sysex[9] == 2) && (usb.sysex[10] == 1) && (usb.sysex[11] == 5) && (memcmp(&usb.sysex[12], "CLEAN", 5) == 0);
    check(is_valid, "with the name and the number of the preset");

    name = "\xC3\x84\xEA\xB0\x80 a name with all of 33 letters";
    clear();
    midi_feedback_send_snapshot();
    is_valid = usb.sysex_length <= 96;
    for (uint16_t index = 1; index + 1 < usb.sysex_length; index++)
    {
        is_valid &= usb.sysex[index] < 0x80;
    }
    check(is_valid && (usb.sysex[11] == 32), "a long name with special letters stays a valid message");
}

static void test_off(void)
{
    clear();
    is_enabled = 0;
    midi_feedback_request_snapshot();
    midi_feedback_mark_parameter_source(MIDI_FEEDBACK_SOURCE_USB, TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_queue_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_send_parameter(MIDI_FEEDBACK_SOURCE_MODELLER, TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_send_snapshot();
    check((waiting_count == 0) && (usb.count == 0) && (usb.sysex_count == 0), "nothing is sent while it is switched off");
    is_enabled = 1;
    is_complete = 0;
    midi_feedback_request_snapshot();
    midi_feedback_parameter_changed(TONEX_PARAM_EQ_BASS, 5);
    midi_feedback_send_snapshot();
    check((waiting_count == 0) && (usb.count == 0), "nor before the pedal was read");
    is_complete = 1;
}

int main(void)
{
    tonex_params_init();
    midi_feedback_request_snapshot();
    midi_feedback_parameter_changed(0, 0);
    check(waiting_count == 0, "nothing happens before the start");
    midi_feedback_init();
    test_values();
    test_echo();
    test_snapshot();
    test_off();
    printf("%s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
