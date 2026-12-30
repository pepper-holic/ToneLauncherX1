// The chips with the inputs of the footswitches, and a cable that fails. Exit code 0 on success
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "driver/i2c_master.h"
#include "CH422G.h"
#include "SX1509.h"

#define REGISTERS       0x40
#define MODE_ADDRESS    CH422G_Mode
#define INPUT_ADDRESS   CH422G_IO_IN
#define OUTPUT_ADDRESS  CH422G_IO_OUT
#define REG_DIR_B       0x0E
#define REG_DIR_A       0x0F
#define REG_PULLUP_A    0x07
#define REG_PULLDOWN_A  0x09
#define REG_DATA_B      0x10
#define REG_DATA_A      0x11

struct fake_chip
{
    uint16_t address;
    uint8_t value;                  // of the chips that have one register for each address
    uint8_t registers[REGISTERS];
};

static struct fake_chip chips[8];
static int chip_count;
static int transfers;
static int failing_transfer;        // the number of the one that fails, 0 for none
static int locks;
static int lock_errors;
static int failures;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

int xSemaphoreTake(SemaphoreHandle_t mutex, uint32_t ticks) { lock_errors += locks++ != 0; return pdTRUE; }
void xSemaphoreGive(SemaphoreHandle_t mutex) { lock_errors += --locks != 0; }

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus, const i2c_device_config_t* config, i2c_master_dev_handle_t* device)
{
    chips[chip_count].address = config->device_address;
    *device = &chips[chip_count++];
    return ESP_OK;
}

static bool is_failing(void)
{
    return (locks != 1) || (++transfers == failing_transfer);
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t device, const uint8_t* data, size_t length, int timeout_ms)
{
    if (is_failing())
    {
        return ESP_FAIL;
    }
    if (length == 2)
    {
        device->registers[data[0]] = data[1];
    }
    else
    {
        device->value = data[0];
    }
    return ESP_OK;
}

esp_err_t i2c_master_receive(i2c_master_dev_handle_t device, uint8_t* data, size_t length, int timeout_ms)
{
    if (is_failing())
    {
        return ESP_FAIL;
    }
    *data = device->value;
    return ESP_OK;
}

esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t device, const uint8_t* data, size_t length, uint8_t* answer, size_t answer_length, int timeout_ms)
{
    if (is_failing())
    {
        return ESP_FAIL;
    }
    memcpy(answer, &device->registers[data[0]], answer_length);
    return ESP_OK;
}

static void fail_at(int transfer)
{
    transfers = 0;
    failing_transfer = transfer;
}

static struct fake_chip* find_chip(uint16_t address, int skip)
{
    for (int index = 0; index < chip_count; index++)
    {
        if ((chips[index].address == address) && (skip-- == 0))
        {
            return &chips[index];
        }
    }
    return NULL;
}

static void test_onboard(void)
{
    uint16_t values = 0;
    uint8_t value = 0;

    CH422G_init(NULL, NULL);
    struct fake_chip* mode = find_chip(MODE_ADDRESS, 1);
    struct fake_chip* input = find_chip(INPUT_ADDRESS, 0);

    mode->value = CH422G_Mode_IO_OE;
    input->value = 0xA5;
    check((CH422G_read_all_input(&values) == ESP_OK) && (values == 0xA5), "all inputs of the board are read");
    check(mode->value == CH422G_Mode_IO_OE, "and the outputs work again after that");
    check((CH422G_read_input(1, &value) == ESP_OK) && (value == 0), "a pressed input");

    bool is_told = true;
    bool is_released = true;
    bool is_restored = true;
    for (int transfer = 1; transfer <= 4; transfer++)
    {
        mode->value = CH422G_Mode_IO_OE;
        input->value = 0;                           // everything would be pressed
        fail_at(transfer);
        is_told &= CH422G_read_input(1, &value) != ESP_OK;
        is_released &= value == 1;
        // the last transfer is the one that brings the outputs back
        is_restored &= (transfer == 4) || (mode->value == CH422G_Mode_IO_OE);
    }
    fail_at(0);
    check(is_told && is_released, "a failed read is told, and never a pressed switch");
    check(is_restored, "the outputs work again after a failed read too");

    CH422G_write_output(3, 0);
    check(find_chip(OUTPUT_ADDRESS, 0)->value == 0xF7, "one output is switched");
    CH422G_write_output(3, 1);
    check(find_chip(OUTPUT_ADDRESS, 0)->value == 0xFF, "and back, without the others");
    fail_at(1);
    check(CH422G_write_output(3, 0) != ESP_OK, "a failed write is told");
    fail_at(0);
}

static void test_external(void)
{
    uint16_t values = 0;
    uint8_t value = 9;

    check(SX1509_Init(NULL, NULL, 0x55) != ESP_OK, "an address that the chip can't have is refused");
    fail_at(1);
    check(SX1509_Init(NULL, NULL, SX1509_ADDRESS_3E) != ESP_OK, "a missing chip is noticed");
    fail_at(0);
    check(SX1509_Init(NULL, NULL, SX1509_ADDRESS_71) == ESP_OK, "a chip is found");
    struct fake_chip* chip = &chips[chip_count - 1];

    bool is_set = true;
    for (uint8_t pin = 0; pin < 16; pin++)
    {
        is_set &= SX1509_gpioMode(pin, EXPANDER_INPUT_PULLUP) == ESP_OK;
    }
    check(is_set && (chip->registers[REG_DIR_A] == 0xFF) && (chip->registers[REG_DIR_B] == 0xFF) && (chip->registers[REG_PULLUP_A] == 0xFF)
        && (chip->registers[REG_PULLDOWN_A] == 0), "all pins become inputs for switches");
    check(SX1509_gpioMode(16, EXPANDER_INPUT) != ESP_OK, "there is no pin 16");

    chip->registers[REG_DATA_A] = 0xFE;
    chip->registers[REG_DATA_B] = 0x7F;
    check((SX1509_getPinValues(&values) == ESP_OK) && (values == 0x7FFE), "all switches are read");
    check((SX1509_digitalRead(0, &value) == ESP_OK) && (value == 0), "the first switch");
    check((SX1509_digitalRead(15, &value) == ESP_OK) && (value == 0) && (SX1509_digitalRead(14, &value) == ESP_OK) && (value == 1), "the last ones");
    check(SX1509_digitalRead(16, &value) != ESP_OK, "one that doesn't exist");

    fail_at(1);
    bool is_told = SX1509_getPinValues(&values) != ESP_OK;
    fail_at(2);
    is_told &= SX1509_getPinValues(&values) != ESP_OK;
    fail_at(1);
    is_told &= SX1509_digitalRead(0, &value) != ESP_OK;
    check(is_told, "a failed read of the switches is told");

    is_told = true;
    for (int transfer = 1; transfer <= 4; transfer++)
    {
        fail_at(transfer);
        is_told &= SX1509_gpioMode(2, EXPANDER_INPUT_PULLUP) != ESP_OK;
    }
    fail_at(0);
    check(is_told, "a pin that couldn't be set up is told, at each step");
    chip->registers[REG_PULLUP_A] = 0;
    fail_at(1);
    SX1509_gpioMode(2, EXPANDER_INPUT_PULLUP);
    fail_at(0);
    check(chip->registers[REG_PULLUP_A] & 4, "the other steps are done anyway");

    SX1509_gpioMode(2, EXPANDER_OUTPUT_PULLDOWN);
    check(!(chip->registers[REG_DIR_A] & 4) && !(chip->registers[REG_PULLUP_A] & 4) && (chip->registers[REG_PULLDOWN_A] & 4), "an output isn't pulled both ways");
    SX1509_digitalWrite(2, 0);
    SX1509_digitalWrite(9, 1);
    check(!(chip->registers[REG_DATA_A] & 4) && (chip->registers[REG_DATA_B] & 2), "outputs are switched");
}

int main(void)
{
    test_onboard();
    test_external();
    check((locks == 0) && (lock_errors == 0), "the lock is given back each time");
    printf("%s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
