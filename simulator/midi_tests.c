// MIDI data as cables, Bluetooth and other devices send it, also cut off and damaged
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "midi_parser.h"

#define ROUNDS  200000

static int failures;
static char seen[512];
static bool is_in_range = true;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static void add(const char* text)
{
    if (strlen(seen) + strlen(text) < sizeof(seen))
    {
        strcat(seen, text);
    }
}

static void on_program(uint8_t channel, uint8_t program, void* arg)
{
    char text[20];
    snprintf(text, sizeof(text), "P%d:%d ", channel, program);
    add(text);
    is_in_range &= (channel < 16) && (program < 128);
}

static void on_control(uint8_t channel, uint8_t number, uint8_t value, void* arg)
{
    char text[20];
    snprintf(text, sizeof(text), "C%d:%d=%d ", channel, number, value);
    add(text);
    is_in_range &= (channel < 16) && (number < 128) && (value < 128);
}

static const tMidiHandlers handlers = {on_program, on_control, NULL};

#define WIRE(name, expected, ...) check_wire((const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}), expected, name)
#define PACKET(name, expected, ...) check_packet((const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}), expected, name)

// at once, and byte by byte
static void check_wire(const uint8_t* data, uint16_t length, const char* expected, const char* name)
{
    tMidiParser whole = {0};
    tMidiParser bytes = {0};

    seen[0] = 0;
    midi_parser_feed(&whole, data, length, &handlers);
    bool passed = strcmp(seen, expected) == 0;
    seen[0] = 0;
    for (uint16_t index = 0; index < length; index++)
    {
        midi_parser_feed(&bytes, &data[index], 1, &handlers);
    }
    passed &= strcmp(seen, expected) == 0;
    if (!passed)
    {
        printf("  %s, not %s\n", seen, expected);
    }
    check(passed, name);
}

static void check_packet(const uint8_t* data, uint16_t length, const char* expected, const char* name)
{
    seen[0] = 0;
    midi_parser_feed_packet(data, length, &handlers);
    if (strcmp(seen, expected) != 0)
    {
        printf("  %s, not %s\n", seen, expected);
    }
    check(strcmp(seen, expected) == 0, name);
}

static void test_random(void)
{
    tMidiParser parser = {0};

    srand(3);
    for (int round = 0; round < ROUNDS; round++)
    {
        uint16_t length = (uint16_t)(rand() % 40);
        uint8_t* data = malloc(length + 1);
        for (uint16_t index = 0; index < length; index++)
        {
            data[index] = (uint8_t)rand();
        }
        seen[0] = 0;
        midi_parser_feed(&parser, data, length, &handlers);
        midi_parser_feed_packet(data, length, &handlers);
        free(data);
    }
    check(is_in_range, "random data never gives a number over 127");
}

int test_midi(void)
{
    WIRE("cable: program and control change", "P0:5 C0:102=64 ", 0xC0, 5, 0xB0, 102, 64);
    WIRE("cable: several without a new status", "C1:14=127 C1:18=0 P2:1 P2:2 ", 0xB1, 14, 127, 18, 0, 0xC2, 1, 2);
    WIRE("cable: a clock in the middle changes nothing", "C0:14=127 P0:3 ", 0xF8, 0xB0, 0xF8, 14, 0xFE, 127, 0xC0, 0xF8, 3, 0xF8);
    WIRE("cable: notes, bends and pressure are skipped", "P0:1 ", 0x90, 60, 100, 0xE0, 0, 64, 0xD0, 9, 9, 0x80, 60, 0, 0xC0, 1);
    WIRE("cable: a long message is skipped", "P0:1 ", 0xC0, 0xF0, 1, 2, 3, 0xF7, 4, 5, 0xC0, 1);
    WIRE("cable: a cut off message is dropped", "P0:7 ", 0xB0, 14, 0xC0, 7);
    WIRE("cable: starts in the middle of a message", "P0:7 ", 14, 127, 0xC0, 7);

    PACKET("Bluetooth: program change", "P0:3 ", 0x80, 0x80, 0xC0, 3);
    PACKET("Bluetooth: control change", "C0:3=0 ", 0x80, 0x80, 0xB0, 3, 0);
    PACKET("Bluetooth: many in one packet", "P0:0 C0:34=127 C0:67=0 C0:12=33 P0:2 ",
        0x80, 0x80, 0xC0, 0, 0x80, 0xB0, 0x22, 0x7F, 0x43, 0, 0x0C, 0x21, 0x80, 0xC0, 2);
    PACKET("Bluetooth: a timestamp before more of the same", "C0:1=2 C0:3=4 ", 0x80, 0xB5, 0xB0, 1, 2, 0xB6, 3, 4);
    PACKET("Bluetooth: a timestamp that looks like a status", "P0:9 ", 0xA0, 0xB0, 0xC0, 9);
    PACKET("Bluetooth: a clock", "P0:9 ", 0x80, 0x81, 0xF8, 0x82, 0xC0, 9);
    PACKET("without a header", "P0:4 ", 0xC0, 4);
    PACKET("cut off", "", 0x80, 0x80, 0xB0, 3);
    PACKET("only a header", "", 0x80, 0x80);
    PACKET("one byte", "", 0xC0);
    test_random();
    return failures;
}
