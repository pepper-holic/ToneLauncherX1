#ifndef _FIRMWARE_UPDATE_H
#define _FIRMWARE_UPDATE_H

#include "esp_http_server.h"

#define FIRMWARE_UPDATE_HANDLERS    2

// Takes a new firmware from the web page, at /update. Written to the app slot that isn't running
void firmware_update_register(httpd_handle_t server);

// Keeps this firmware after it ran for a while. Before that, a restart goes back to the previous one
void firmware_update_confirm_later(void);

#endif
