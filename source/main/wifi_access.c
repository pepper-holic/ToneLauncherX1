#include "wifi_access.h"

#define MAX_ID      31

static uint32_t get_bit(uint8_t id)
{
    return (id <= MAX_ID) ? (1UL << id) : 0;
}

void wifi_access_joined(tWifiAccess* access, uint8_t id)
{
    access->clients = access->clients | get_bit(id);
}

void wifi_access_left(tWifiAccess* access, uint8_t id)
{
    access->clients = access->clients & ~get_bit(id);
    access->has_one_left = true;
}

bool wifi_access_has_clients(const tWifiAccess* access)
{
    return access->clients != 0;
}

bool wifi_access_should_stop(tWifiAccess* access, uint32_t time_ms)
{
    if (access->is_stopped || wifi_access_has_clients(access) || (!access->has_one_left && (time_ms < WIFI_ACCESS_TIME_MS)))
    {
        return false;
    }
    access->is_stopped = true;
    return true;
}
