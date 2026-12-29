#pragma once

#include <stdbool.h>
#include <stdint.h>

#define DIRTY_AREAS_MAX     32

// pixels, the ends are included
typedef struct
{
    int16_t x1;
    int16_t y1;
    int16_t x2;
    int16_t y2;
} tScreenArea;

// what was drawn in one frame
typedef struct
{
    tScreenArea areas[DIRTY_AREAS_MAX];
    uint8_t count;
} tDirtyAreas;

void dirty_areas_clear(tDirtyAreas* dirty);
void dirty_areas_add(tDirtyAreas* dirty, const tScreenArea* area);      // strips of the same area become one
bool dirty_areas_is_inside(const tScreenArea* area, const tScreenArea* other);
