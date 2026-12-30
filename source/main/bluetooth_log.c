#include <stdbool.h>
#include "bluetooth_log.h"
#include "event_log.h"

#define LONG_SEARCH     10      // seconds. A shorter one is nothing to note

typedef enum
{
    SEARCHING,
    CONNECTING,
    READY
} tState;

static tState state = SEARCHING;
static uint32_t search_start;
static uint32_t search_time;

static uint16_t get_detail(uint32_t reason)
{
    uint32_t seconds = (search_time < UINT8_MAX) ? search_time : UINT8_MAX;

    reason = (reason < UINT8_MAX) ? reason : UINT8_MAX;
    return (uint16_t)((reason << 8) | seconds);
}

static void search_again(uint32_t now)
{
    state = SEARCHING;
    search_start = now;
}

void bluetooth_log_found(uint32_t now)
{
    search_time = now - search_start;
    state = CONNECTING;
}

void bluetooth_log_failed(tBluetoothStep step, uint32_t reason, uint32_t now)
{
    if (state == CONNECTING)
    {
        event_log_add_detail(LOG_BLUETOOTH_FAILED, (uint8_t)step, get_detail(reason));
        search_again(now);
    }
}

void bluetooth_log_ready(void)
{
    if ((state == CONNECTING) && (search_time >= LONG_SEARCH))
    {
        event_log_add_detail(LOG_BLUETOOTH_SEARCHED, 0, get_detail(0));
    }
    state = READY;
}

void bluetooth_log_disconnected(uint32_t reason, uint32_t now)
{
    if (state == READY)
    {
        search_again(now);
    }
    bluetooth_log_failed(BLUETOOTH_STEP_DISCONNECTED, reason, now);
}
