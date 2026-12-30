#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_heap_caps.h"
#include "kept_messages.h"

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

bool kept_messages_init(tKeptMessages* list, uint16_t size, uint16_t capacity, tKeptMessageSame is_same)
{
    uint8_t* items = heap_caps_calloc(capacity, size, MALLOC_CAP_SPIRAM);

    *list = (tKeptMessages){.items = items, .size = size, .capacity = (items != NULL) ? capacity : 0, .is_same = is_same};
    return items != NULL;
}

static uint8_t* find(const tKeptMessages* list, const void* message)
{
    for (uint16_t index = 0; index < list->count; index++)
    {
        if (list->is_same(&list->items[index * list->size], message))
        {
            return &list->items[index * list->size];
        }
    }
    return NULL;
}

static void remove_item(tKeptMessages* list, uint8_t* item)
{
    list->count--;
    memmove(item, item + list->size, &list->items[list->count * list->size] - item);
}

bool kept_messages_add(tKeptMessages* list, const void* message)
{
    portENTER_CRITICAL(&lock);
    uint8_t* place = find(list, message);
    if ((place == NULL) && (list->count < list->capacity))
    {
        place = &list->items[list->count++ * list->size];
    }
    if (place != NULL)
    {
        memcpy(place, message, list->size);
    }
    portEXIT_CRITICAL(&lock);
    return place != NULL;
}

void kept_messages_forget(tKeptMessages* list, const void* message)
{
    portENTER_CRITICAL(&lock);
    uint8_t* place = find(list, message);
    if (place != NULL)
    {
        remove_item(list, place);
    }
    portEXIT_CRITICAL(&lock);
}

bool kept_messages_take(tKeptMessages* list, void* message)
{
    portENTER_CRITICAL(&lock);
    bool is_found = list->count > 0;
    if (is_found)
    {
        memcpy(message, list->items, list->size);
        remove_item(list, list->items);
    }
    portEXIT_CRITICAL(&lock);
    return is_found;
}
