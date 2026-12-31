// Use the firmware skin reader on a desktop, backed by the packaged file.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_partition.h"
#include "esp_rom_crc.h"

const esp_partition_t* esp_partition_find_first(int type, int subtype, const char* name)
{
    static esp_partition_t skins;
    if (!skins.data)
    {
        FILE* file = fopen("source/skin_images/16bit/skins.bin", "rb");
        if (!file)
        {
            return NULL;
        }
        long length = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
        rewind(file);
        uint8_t* data = length > 0 && length <= 0x7D0000 ? malloc(length) : NULL;
        if (!data || fread(data, 1, length, file) != (size_t)length)
        {
            free(data);
            fclose(file);
            return NULL;
        }
        fclose(file);
        // Exercise an app-only upgrade with a different row count. Leave
        // the individual compressed skins and the real pack untouched.
        if (getenv("TLX_STALE_SKIN_ROWS") && length >= 56 && !memcmp(data + 32, "ROW1", 4))
            data[48] ^= 1;
        skins.data = data;
        skins.size = length;
    }
    return &skins;
}

esp_err_t esp_partition_read(const esp_partition_t* part, size_t offset, void* dst, size_t size)
{
    if (offset > part->size || size > part->size - offset)
    {
        return ESP_FAIL;
    }
    memcpy(dst, part->data + offset, size);
    return ESP_OK;
}

esp_err_t esp_partition_mmap(const esp_partition_t* part, size_t offset, size_t size, int mode,
                             const void** block, esp_partition_mmap_handle_t* handle)
{
    if (offset > part->size || size > part->size - offset)
    {
        return ESP_FAIL;
    }
    *handle = part->data + offset;
    *block = *handle;
    return ESP_OK;
}

void esp_partition_munmap(esp_partition_mmap_handle_t handle) {}

uint32_t esp_rom_crc32_le(uint32_t crc, const uint8_t* data, uint32_t size)
{
    static uint32_t table[256];
    if (!table[1])
    {
        for (unsigned i = 0; i < 256; i++)
        {
            uint32_t value = i;
            for (unsigned bit = 0; bit < 8; bit++)
            {
                value = (value >> 1) ^ ((value & 1) ? 0xedb88320u : 0);
            }
            table[i] = value;
        }
    }
    crc = ~crc;
    while (size--)
    {
        crc = table[(crc ^ *data++) & 255] ^ (crc >> 8);
    }
    return ~crc;
}
