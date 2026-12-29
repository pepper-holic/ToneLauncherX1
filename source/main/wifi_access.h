#ifndef _WIFI_ACCESS_H
#define _WIFI_ACCESS_H

#include <stdbool.h>
#include <stdint.h>

#define WIFI_ACCESS_TIME_MS     60000

// Who is connected to the access point, and when it has to stop
typedef struct
{
    volatile uint32_t clients;      // one bit for each phone. Changed by the WiFi events only
    volatile bool has_one_left;
    bool is_stopped;
} tWifiAccess;

void wifi_access_joined(tWifiAccess* access, uint8_t id);
void wifi_access_left(tWifiAccess* access, uint8_t id);
bool wifi_access_has_clients(const tWifiAccess* access);

// for the mode that lasts a minute: true once, when nobody came in time or the last one has left
bool wifi_access_should_stop(tWifiAccess* access, uint32_t time_ms);

#endif
