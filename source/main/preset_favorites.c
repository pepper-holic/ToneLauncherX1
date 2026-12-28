#include <string.h>
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "control.h"
#include "preset_favorites.h"

#define NVS_NAMESPACE       "storage"
#define NVS_KEY_FAVORITES   "favorites"

static const char* TAG = "app_favorites";

static uint8_t Favorites[MAX_SUPPORTED_PRESETS];

void preset_favorites_load(void)
{
    nvs_handle_t handle;
    size_t length = sizeof(Favorites);

    memset((void*)Favorites, 0, sizeof(Favorites));

    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    {
        return;
    }

    esp_err_t err = nvs_get_blob(handle, NVS_KEY_FAVORITES, (void*)Favorites, &length);
    if ((err != ESP_OK) && (err != ESP_ERR_NVS_NOT_FOUND))
    {
        ESP_LOGE(TAG, "Load failed: %s", esp_err_to_name(err));
        memset((void*)Favorites, 0, sizeof(Favorites));
    }

    nvs_close(handle);
}

bool preset_favorites_is_set(uint8_t preset)
{
    return (preset < MAX_SUPPORTED_PRESETS) && (Favorites[preset] == 1);
}

void preset_favorites_set(uint8_t preset, bool is_favorite)
{
    if (preset < MAX_SUPPORTED_PRESETS)
    {
        Favorites[preset] = is_favorite ? 1 : 0;
    }
}

esp_err_t preset_favorites_save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_OK)
    {
        err = nvs_set_blob(handle, NVS_KEY_FAVORITES, (void*)Favorites, sizeof(Favorites));
        if (err == ESP_OK)
        {
            err = nvs_commit(handle);
        }
        nvs_close(handle);
    }

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Save failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t preset_favorites_clear(void)
{
    memset((void*)Favorites, 0, sizeof(Favorites));
    return preset_favorites_save();
}
