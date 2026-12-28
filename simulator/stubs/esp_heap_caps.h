#pragma once
#include <stdlib.h>
#define MALLOC_CAP_SPIRAM 0
#define MALLOC_CAP_8BIT 0
#define MALLOC_CAP_INTERNAL 0
#define heap_caps_malloc(size, caps) malloc(size)
#define heap_caps_calloc(count, size, caps) calloc(count, size)
#define heap_caps_realloc(ptr, size, caps) realloc(ptr, size)
#define heap_caps_free(ptr) free(ptr)
#define MALLOC_CAP_DMA 0
#define heap_caps_print_heap_info(caps)
