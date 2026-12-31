#include <stdbool.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_partition.h"
#include "esp_rom_crc.h"
#include "skin_image.h"
#include "display_ws349.h"

#define LEGACY_SIZE     (100u * 8u)
#define AMP_SIZE        (4u + 397u * 133u * 3u)
#define PEDAL_SIZE      (4u + 163u * 133u * 3u)
#define LZ4_MAGIC       0x345a4c54u   // TLZ4, little endian

typedef struct
{
    uint32_t offset;
    uint32_t stored;
    uint32_t raw;
    uint32_t crc;
} tEntry;

_Static_assert(sizeof(lv_img_header_t) == 4 && LV_IMG_PX_SIZE_ALPHA_BYTE == 3, "Expected LVGL RGB565 + alpha");

// Read a literal or match length, including continuation bytes. The
// caller limits the input to one block no larger than LZ4_compressBound.
static bool length_of(const uint8_t** input, const uint8_t* end, size_t* length)
{
    if (*length == 15)
    {
        uint8_t extra;
        do
        {
            if (*input == end)
            {
                return false;
            }
            extra = *(*input)++;
            *length += extra;
        } while (extra == 255);
    }
    return true;
}

// One independent LZ4 block, without a frame, dictionary or size prefix.
static bool unpack(const uint8_t* input, size_t stored, uint8_t* output, size_t raw)
{
    const uint8_t* end = input + stored;
    size_t written = 0;
    while (input < end)
    {
        uint8_t token = *input++;
        size_t literals = token >> 4;
        if (!length_of(&input, end, &literals) || literals > (size_t)(end - input) || literals > raw - written)
        {
            return false;
        }
        memcpy(output + written, input, literals);
        input += literals;
        written += literals;
        if (input == end)
        {
            return written == raw;
        }
        if (end - input < 2)
        {
            return false;
        }
        size_t distance = input[0] | (input[1] << 8);
        input += 2;
        size_t match = token & 15;
        if (!distance || distance > written || !length_of(&input, end, &match) || match + 4 > raw - written)
        {
            return false;
        }
        match += 4;
        // Repetitions may reference bytes just produced by this match.
        while (match)
        {
            size_t chunk = match < distance ? match : distance;
            memcpy(output + written, output + written - distance, chunk);
            written += chunk;
            match -= chunk;
            distance += chunk;
        }
    }
    return false;
}

const uint8_t* skin_image_open(tSkinImage* slot, uint8_t skin, lv_img_header_t* header)
{
    const esp_partition_t* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, 0x40, "skins");
    uint32_t info[8];
    if (!part || esp_partition_read(part, 0, info, sizeof(info)) != ESP_OK)
    {
        return NULL;
    }

    tEntry entry = {0};
    bool compressed = info[0] == LZ4_MAGIC;
    size_t first = LEGACY_SIZE;
    size_t limit = part->size;
    if (compressed)
    {
        uint32_t count = info[4];
        if (info[2] != 1 || count > 255 || skin >= count || info[6] > limit)
        {
            return NULL;
        }
        first += count * sizeof(entry);
        limit = info[6];
        if (esp_partition_read(part, LEGACY_SIZE + skin * sizeof(entry), &entry, sizeof(entry)) != ESP_OK)
        {
            return NULL;
        }
    }
    else
    {
        if (skin >= 100 || esp_partition_read(part, skin * 8, &entry, 8) != ESP_OK)
        {
            return NULL;
        }
        entry.raw = entry.stored;
    }
    if ((entry.raw != AMP_SIZE && entry.raw != PEDAL_SIZE) || entry.offset < first || entry.offset > limit
        || !entry.stored || entry.stored > limit - entry.offset || entry.stored > entry.raw + entry.raw / 255 + 16)
    {
        return NULL;
    }
    if (!slot->buffer)
    {
        slot->buffer = heap_caps_malloc(AMP_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!slot->buffer)
        {
            return NULL;
        }
    }
    if (compressed)
    {
        const void* block;
        esp_partition_mmap_handle_t handle;
        if (esp_partition_mmap(part, entry.offset, entry.stored, ESP_PARTITION_MMAP_DATA, &block, &handle) != ESP_OK)
        {
            return NULL;
        }
        bool ok = unpack(block, entry.stored, slot->buffer, entry.raw);
        esp_partition_munmap(handle);
        if (!ok || esp_rom_crc32_le(0, slot->buffer, entry.raw) != entry.crc)
        {
            return NULL;
        }
    }
    else if (esp_partition_read(part, entry.offset, slot->buffer, entry.raw) != ESP_OK)
    {
        return NULL;
    }
    memcpy(header, slot->buffer, sizeof(*header));
    if (header->cf != LV_IMG_CF_TRUE_COLOR_ALPHA || header->always_zero || header->reserved
        || header->h != 133 || header->w != (entry.raw == AMP_SIZE ? 397 : 163))
    {
        return NULL;
    }
    return slot->buffer + sizeof(*header);
}

void skin_image_close(tSkinImage* slot)
{
    heap_caps_free(slot->buffer);
    slot->buffer = NULL;
}

// Only the main image lives for the lifetime of the display.
bool skin_image_show(lv_obj_t* object, uint8_t skin)
{
    static tSkinImage main_image;
    static lv_img_dsc_t image;
    lv_img_set_src(object, NULL);
    lv_img_cache_invalidate_src(&image);
    image.data = skin_image_open(&main_image, skin, &image.header);
    if (!image.data)
    {
        lv_obj_invalidate(object);
        return false;
    }
    image.data_size = image.header.w * image.header.h * LV_IMG_PX_SIZE_ALPHA_BYTE;
#ifdef HAS_WS349_UI
    if (ws349_active()) ws349_fit_skin(&image);
#endif
    lv_img_set_src(object, &image);
    return true;
}
