#include <stdint.h>
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "ui_language.h"

#define NVS_NAMESPACE       "ui"
#define NVS_KEY_LANGUAGE    "language"

static const char* TAG = "app_language";

static tLanguage Language = LANGUAGE_NONE;

void ui_language_load(void)
{
    nvs_handle_t handle;
    uint8_t value = LANGUAGE_NONE;
    size_t length = sizeof(value);

    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    {
        // nothing was saved yet
        return;
    }
    if ((nvs_get_blob(handle, NVS_KEY_LANGUAGE, (void*)&value, &length) == ESP_OK) && (value < LANGUAGE_COUNT))
    {
        Language = (tLanguage)value;
    }
    nvs_close(handle);
}

tLanguage ui_language_get(void)
{
    return Language;
}

bool ui_language_is_english(void)
{
    return Language == LANGUAGE_ENGLISH;
}

esp_err_t ui_language_save(tLanguage language)
{
    nvs_handle_t handle;
    uint8_t value = (uint8_t)language;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY_LANGUAGE, (void*)&value, sizeof(value));
        if (err == ESP_OK)
        {
            err = nvs_commit(handle);
        }
        nvs_close(handle);
    }

    if (err == ESP_OK)
    {
        Language = language;
    }
    else
    {
        ESP_LOGE(TAG, "Save failed: %s", esp_err_to_name(err));
    }
    return err;
}
