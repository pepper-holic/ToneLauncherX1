#include <string.h>
#include "esp_log.h"
#include "esp_partition.h"
#include "skin_image.h"

#define PARTITION_TYPE      0x40
#define PARTITION_NAME      "skins"

typedef struct
{
    uint32_t offset;
    uint32_t length;
} tEntry;

static const char* TAG = "app_skin_image";

static esp_partition_mmap_handle_t mapping = 0;

const uint8_t* skin_image_open(uint8_t skin, lv_img_header_t* header)
{
    const esp_partition_t* partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, PARTITION_TYPE, PARTITION_NAME);
    const void* data;
    tEntry entry;

    skin_image_close();
    if ((partition == NULL) || (esp_partition_read(partition, skin * sizeof(entry), &entry, sizeof(entry)) != ESP_OK)
        || (entry.length <= sizeof(*header)) || (entry.length > partition->size))
    {
        return NULL;
    }

    esp_err_t err = esp_partition_mmap(partition, entry.offset, entry.length, ESP_PARTITION_MMAP_DATA, &data, &mapping);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Picture %d not mapped: %s", (int)skin, esp_err_to_name(err));
        mapping = 0;
        return NULL;
    }
    memcpy((void*)header, data, sizeof(*header));
    if (entry.length - sizeof(*header) < header->w * header->h * LV_IMG_PX_SIZE_ALPHA_BYTE)
    {
        skin_image_close();
        return NULL;
    }
    return (const uint8_t*)data + sizeof(*header);
}

void skin_image_close(void)
{
    if (mapping != 0)
    {
        esp_partition_munmap(mapping);
        mapping = 0;
    }
}
