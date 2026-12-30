#include "sdkconfig.h"


#include <string.h>
#include "lvgl.h"
#include "screens.h"
#include "display_chain.h"
#include "display_stage.h"
#include "display_widgets.h"

#define TILE_MARGIN_X           4
#define TILE_MARGIN_Y           8
#define TAB_COUNT               8

static lv_obj_t* tabs;
static lv_obj_t* chain;
static uint8_t order[TAB_COUNT];            // tab at each place, from left to right
static uint32_t shown_lamps;
static int32_t pressed_place = -1;

static uint32_t get_lamps(void)
{
    uint32_t lamps = 0;

    for (uint32_t index = 0; index < TAB_COUNT; index++)
    {
        lamps |= (uint32_t)display_stage_is_on(index) << index;
    }
    return lamps;
}

// the cabinet is part of the Amp tab, and Global is last
static void get_order(uint8_t* tabs_in_order)
{
    uint8_t stages[STAGE_COUNT];
    uint32_t count = display_stage_get_order(stages);

    for (uint32_t index = 0; index < count; index++)
    {
        if (stages[index] != STAGE_CAB)
        {
            *tabs_in_order++ = stages[index];
        }
    }
    *tabs_in_order = STAGE_GLOBAL;
}

static void draw_chain(lv_event_t* e)
{
    lv_draw_ctx_t* draw = lv_event_get_draw_ctx(e);
    const lv_area_t* area = &chain->coords;
    lv_coord_t width = lv_area_get_width(area) / TAB_COUNT;

    // Global is not in the signal path, so the cable ends at the last effect
    display_stage_draw_background(draw, area, area->x2 - width - width / 2);

    for (uint32_t index = 0; index < TAB_COUNT; index++)
    {
        lv_area_t place = {area->x1 + index * width + TILE_MARGIN_X, area->y1 + TILE_MARGIN_Y,
            area->x1 + (index + 1) * width - 1 - TILE_MARGIN_X, area->y2 - TILE_MARGIN_Y};
        if ((int32_t)index == pressed_place)
        {
            lv_area_move(&place, 0, PRESS_DEPTH);
        }
        display_stage_draw(draw, order[index], &place, order[index] == lv_tabview_get_tab_act(tabs), NULL);
    }
}

static void show_stage(uint32_t place)
{
    lv_tabview_set_act(tabs, order[place], LV_ANIM_OFF);
    lv_obj_invalidate(chain);
}

static int32_t get_touched_place(void)
{
    lv_point_t point;

    lv_indev_get_point(lv_indev_get_act(), &point);
    int32_t place = (point.x - chain->coords.x1) * TAB_COUNT / lv_obj_get_width(chain);
    return LV_CLAMP(0, place, TAB_COUNT - 1);
}

static void chain_clicked(lv_event_t* e)
{
    show_stage(get_touched_place());
}

static void chain_pressed(lv_event_t* e)
{
    pressed_place = get_touched_place();
    lv_obj_invalidate(chain);
}

static void chain_released(lv_event_t* e)
{
    pressed_place = -1;
    lv_obj_invalidate(chain);
}

// to the neighbor in the chain, which is not always the next tab
static void content_swiped(lv_event_t* e)
{
    lv_dir_t direction = lv_indev_get_gesture_dir(lv_indev_get_act());
    uint32_t place = 0;

    while ((place < TAB_COUNT - 1) && (order[place] != lv_tabview_get_tab_act(tabs)))
    {
        place++;
    }

    if ((direction == LV_DIR_LEFT) && (place < TAB_COUNT - 1))
    {
        show_stage(place + 1);
    }
    else if ((direction == LV_DIR_RIGHT) && (place > 0))
    {
        show_stage(place - 1);
    }
    else
    {
        return;
    }

    // or it would touch the knob below the finger as well
    lv_indev_wait_release(lv_indev_get_act());
}

void display_chain_create(lv_obj_t* tab_view)
{
    lv_obj_t* buttons = lv_tabview_get_tab_btns(tab_view);
    lv_obj_t* content = lv_tabview_get_content(tab_view);

    tabs = tab_view;
    get_order(order);
    lv_obj_set_height(buttons, CHAIN_HEIGHT);

    // covers the buttons, which can't change places
    chain = lv_obj_create(buttons);
    lv_obj_remove_style_all(chain);
    lv_obj_set_size(chain, LV_HOR_RES, CHAIN_HEIGHT);
    lv_obj_align(chain, LV_ALIGN_TOP_LEFT, -lv_obj_get_style_pad_left(buttons, LV_PART_MAIN), -lv_obj_get_style_pad_top(buttons, LV_PART_MAIN));
    lv_obj_clear_flag(chain, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(chain, draw_chain, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(chain, chain_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(chain, chain_pressed, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(chain, chain_released, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(chain, chain_released, LV_EVENT_PRESS_LOST, NULL);

    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(content, content_swiped, LV_EVENT_GESTURE, NULL);
}

void display_chain_refresh(void)
{
    uint8_t new_order[TAB_COUNT];
    uint32_t lamps = get_lamps();

    get_order(new_order);
    if ((lamps != shown_lamps) || (memcmp(order, new_order, sizeof(order)) != 0))
    {
        shown_lamps = lamps;
        memcpy(order, new_order, sizeof(order));
        lv_obj_invalidate(chain);
    }
}
