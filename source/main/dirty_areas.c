#include <stdbool.h>
#include <stdint.h>
#include "dirty_areas.h"

void dirty_areas_clear(tDirtyAreas* dirty)
{
    dirty->count = 0;
}

static int16_t get_lower(int16_t first, int16_t second)
{
    return (first < second) ? first : second;
}

static int16_t get_higher(int16_t first, int16_t second)
{
    return (first > second) ? first : second;
}

void dirty_areas_add(tDirtyAreas* dirty, const tScreenArea* area)
{
    if (dirty->count > 0)
    {
        tScreenArea* last = &dirty->areas[dirty->count - 1];
        bool is_same_width = (last->x1 == area->x1) && (last->x2 == area->x2);
        // a turned screen is drawn from the bottom to the top
        bool is_next = (area->y1 == last->y2 + 1) || (area->y2 == last->y1 - 1);

        if ((is_same_width && is_next) || (dirty->count == DIRTY_AREAS_MAX))
        {
            last->x1 = get_lower(last->x1, area->x1);
            last->y1 = get_lower(last->y1, area->y1);
            last->x2 = get_higher(last->x2, area->x2);
            last->y2 = get_higher(last->y2, area->y2);
            return;
        }
    }
    dirty->areas[dirty->count++] = *area;
}

bool dirty_areas_is_inside(const tScreenArea* area, const tScreenArea* other)
{
    return (area->x1 >= other->x1) && (area->x2 <= other->x2) && (area->y1 >= other->y1) && (area->y2 <= other->y2);
}
