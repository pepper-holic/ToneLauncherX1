#ifndef _DISPLAY_STAGE_H
#define _DISPLAY_STAGE_H

#include <stdbool.h>
#include "lvgl.h"

#define COLOR_CHAIN             0x121314

// the first ones are in the order of the tabs
typedef enum
{
    STAGE_GATE,
    STAGE_COMP,
    STAGE_AMP,
    STAGE_EQ,
    STAGE_MOD,
    STAGE_DELAY,
    STAGE_REVERB,
    STAGE_GLOBAL,
    STAGE_CAB,
    STAGE_COUNT
} tStageId;

lv_obj_t* display_stage_enable_switch(tStageId id);
bool display_stage_is_on(tStageId id);

// The stages in the order of the signal, without Global. Returns how many. "stages" needs room for STAGE_COUNT
uint32_t display_stage_get_order(uint8_t* stages);

// "detail" is a small second line, or NULL
void display_stage_draw(lv_draw_ctx_t* draw, tStageId id, const lv_area_t* tile, bool is_selected, const char* detail);

// the dark strip with the cable, that the tiles lie on
void display_stage_draw_background(lv_draw_ctx_t* draw, const lv_area_t* area, lv_coord_t cable_end);

// a small sign with only the first letter. "is_on" doesn't need to be the current state
void display_stage_draw_letter(lv_draw_ctx_t* draw, tStageId id, const lv_area_t* area, bool is_on);

#endif
