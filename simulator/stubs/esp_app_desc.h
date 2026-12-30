#pragma once
typedef struct { char version[256]; } esp_app_desc_t;       // same size as the real one
const esp_app_desc_t* esp_app_get_description(void);
char* esp_app_get_elf_sha256_str(void);
