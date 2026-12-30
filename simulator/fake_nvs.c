// Storage that lasts as long as the program runs
#include <stdbool.h>
#include <string.h>
#include "nvs_flash.h"
#include "nvs.h"

#define MAX_ENTRIES     100
#define MAX_LENGTH      4096

static struct
{
    char key[16];
    nvs_handle_t owner;
    size_t length;
    unsigned char data[MAX_LENGTH];
} entries[MAX_ENTRIES];

static nvs_handle_t current;                 // namespace of the key that is looked for

bool fake_nvs_fails = false;

static int find(const char* key)
{
    for (int index = 0; index < MAX_ENTRIES; index++)
    {
        if ((strcmp(entries[index].key, key) == 0) && ((key[0] == 0) || (entries[index].owner == current)))
        {
            return index;
        }
    }
    return -1;
}

esp_err_t nvs_flash_init_partition(const char* partition) { return ESP_OK; }
esp_err_t nvs_flash_erase_partition(const char* partition) { return ESP_OK; }
esp_err_t nvs_commit(nvs_handle_t handle) { return ESP_OK; }
void nvs_close(nvs_handle_t handle) {}

esp_err_t nvs_open_from_partition(const char* partition, const char* name, nvs_open_mode_t mode, nvs_handle_t* handle)
{
    *handle = 1;
    for (; *name != 0; name++)
    {
        *handle = *handle * 31 + *name;
    }
    return ESP_OK;
}

esp_err_t nvs_open(const char* name, nvs_open_mode_t mode, nvs_handle_t* handle)
{
    return nvs_open_from_partition(NULL, name, mode, handle);
}

esp_err_t nvs_get_blob(nvs_handle_t handle, const char* key, void* value, size_t* length)
{
    current = handle;
    int index = find(key);

    if (index < 0)
    {
        return ESP_ERR_NVS_NOT_FOUND;
    }
    if (*length < entries[index].length)
    {
        return ESP_FAIL;
    }
    *length = entries[index].length;
    memcpy(value, entries[index].data, *length);
    return ESP_OK;
}

esp_err_t nvs_set_blob(nvs_handle_t handle, const char* key, const void* value, size_t length)
{
    current = handle;
    int index = find(key);

    index = (index < 0) ? find("") : index;
    if (fake_nvs_fails || (index < 0) || (length > MAX_LENGTH))
    {
        return ESP_FAIL;
    }
    strcpy(entries[index].key, key);
    entries[index].owner = handle;
    entries[index].length = length;
    memcpy(entries[index].data, value, length);
    return ESP_OK;
}

// strings are kept with their 0, as blobs
esp_err_t nvs_set_str(nvs_handle_t handle, const char* key, const char* value) { return nvs_set_blob(handle, key, value, strlen(value) + 1); }
esp_err_t nvs_get_str(nvs_handle_t handle, const char* key, char* value, size_t* length) { return nvs_get_blob(handle, key, value, length); }

esp_err_t nvs_find_key(nvs_handle_t handle, const char* key, nvs_type_t* type)
{
    current = handle;
    return (find(key) < 0) ? ESP_ERR_NVS_NOT_FOUND : ESP_OK;
}

esp_err_t nvs_erase_key(nvs_handle_t handle, const char* key)
{
    current = handle;
    int index = find(key);

    if (index < 0)
    {
        return ESP_ERR_NVS_NOT_FOUND;
    }
    memset(&entries[index], 0, sizeof(entries[index]));
    return fake_nvs_fails ? ESP_FAIL : ESP_OK;
}

esp_err_t nvs_erase_all(nvs_handle_t handle)
{
    for (int index = 0; !fake_nvs_fails && (index < MAX_ENTRIES); index++)
    {
        if (entries[index].owner == handle)
        {
            memset(&entries[index], 0, sizeof(entries[index]));
        }
    }
    return fake_nvs_fails ? ESP_FAIL : ESP_OK;
}

void fake_nvs_clear(void) { memset(entries, 0, sizeof(entries)); }
esp_err_t nvs_flash_init(void) { return ESP_OK; }
esp_err_t nvs_flash_erase(void) { fake_nvs_clear(); return ESP_OK; }
