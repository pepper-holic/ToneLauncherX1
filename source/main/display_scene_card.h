#ifndef _DISPLAY_SCENE_CARD_H
#define _DISPLAY_SCENE_CARD_H

#include <stdbool.h>
#include "lvgl.h"

typedef enum
{
    CARD_EMPTY,
    CARD_READY,
    CARD_LIT
} tCardState;

// One key of the scenes. A tall one has room below its name for the effects, or for a large value. A short one shows them small
typedef struct
{
    lv_obj_t* box;
    lv_obj_t* head;
    lv_obj_t* name;
    lv_obj_t* status;
    lv_obj_t* chips;            // NULL if there is no room
    uint32_t effects;           // one bit for each tStageId that is on
} tSceneCard;

// "has_effects" is false for the solo boost. The card must stay in memory as long as its objects
void display_scene_card_create(tSceneCard* card, lv_obj_t* parent, const char* name, lv_coord_t x, lv_coord_t width, lv_coord_t height,
    bool has_effects);
void display_scene_card_show(tSceneCard* card, tCardState state, const char* status, uint32_t effects);

#endif
