#pragma once
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define ESP_PARTITION_TYPE_DATA 1
#define ESP_PARTITION_MMAP_DATA 0

typedef struct
{
    uint8_t* data;
    size_t size;
} esp_partition_t;

typedef const uint8_t* esp_partition_mmap_handle_t;
const esp_partition_t* esp_partition_find_first(int type, int subtype, const char* name);
esp_err_t esp_partition_read(const esp_partition_t* part, size_t offset, void* dst, size_t size);
esp_err_t esp_partition_mmap(const esp_partition_t* part, size_t offset, size_t size, int mode,
                             const void** block, esp_partition_mmap_handle_t* handle);
void esp_partition_munmap(esp_partition_mmap_handle_t handle);
