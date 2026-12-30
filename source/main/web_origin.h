#ifndef _WEB_ORIGIN_H
#define _WEB_ORIGIN_H

#include <stdbool.h>

// Pages of other sites may open a WebSocket to the controller through the browser of the user.
// "origin" is NULL for programs, which don't send it
bool web_origin_is_allowed(const char* origin, const char* host);

#endif
