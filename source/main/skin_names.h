#pragma once

#include <stdint.h>

typedef struct
{
    const char* words;
    uint8_t skin;
} tSkinWords;

typedef struct
{
    uint32_t hash;
    uint8_t skin;
} tSkinName;

extern const tSkinWords SkinWords[];
extern const uint32_t SkinWordsCount;

extern const tSkinName SkinNames[];
extern const uint32_t SkinNameCount;
