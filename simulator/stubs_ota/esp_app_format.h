#pragma once
// same sizes as the real ones
#define ESP_IMAGE_HEADER_MAGIC 0xE9
typedef struct { char bytes[24]; } esp_image_header_t;
typedef struct { char bytes[8]; } esp_image_segment_header_t;
