#include <stddef.h>
#include <string.h>
#include "web_origin.h"

#define SCHEME      "http://"

bool web_origin_is_allowed(const char* origin, const char* host)
{
    if (origin == NULL)
    {
        return true;
    }
    return (host != NULL) && (host[0] != 0) && (strncmp(origin, SCHEME, strlen(SCHEME)) == 0)
        && (strcmp(&origin[strlen(SCHEME)], host) == 0);
}
