#ifndef _UI_LANGUAGE_H
#define _UI_LANGUAGE_H

#include <stdbool.h>
#include "esp_err.h"

typedef enum
{
    LANGUAGE_NONE,                  // not chosen yet, shown in Korean
    LANGUAGE_KOREAN,
    LANGUAGE_ENGLISH,
    LANGUAGE_COUNT
} tLanguage;

// call once at startup, after nvs_flash_init(). A reset of the settings keeps it
void ui_language_load(void);
tLanguage ui_language_get(void);
bool ui_language_is_english(void);

// writes to flash. Call control_request_language() instead, from other tasks: the screens are only built at startup
esp_err_t ui_language_save(tLanguage language);

#endif
