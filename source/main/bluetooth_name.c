#include <string.h>
#include "bluetooth_name.h"

bool bluetooth_name_is(const uint8_t* name, uint8_t length, const char* wanted)
{
    while ((length > 0) && (name[length - 1] == 0))
    {
        length--;
    }
    return (length > 0) && (length == strlen(wanted)) && (memcmp(name, wanted, length) == 0);
}
