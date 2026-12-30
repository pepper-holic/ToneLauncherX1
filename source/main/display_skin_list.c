#include <string.h>
#include "esp_heap_caps.h"
#include "lvgl.h"
#include "control.h"
#include "display_dialog.h"
#include "display_skin_list.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "skin_choice.h"
#include "skin_image.h"
#include "skin_merge.h"
#include "skin_order.h"

#define COLUMNS             4
#define CELL_WIDTH          ((LV_HOR_RES - 2 * SCREEN_MARGIN) / COLUMNS)
#define CELL_HEIGHT         84
#define GAP                 6
#define FULL_WIDTH          397         // of the picture of an amp
#define SMALL_WIDTH         176
#define LOAD_PERIOD_MS      10          // one after the other, so that the list opens at once
#define AUTOMATIC_WIDTH     150

static lv_obj_t* overlay = NULL;
static lv_obj_t* cells[SKIN_MAX];
static lv_img_dsc_t images[SKIN_MAX];
static lv_timer_t* loader = NULL;
static tSkinImage thumbnail;
static uint8_t next_position;
static uint32_t opened_preset;

static void list_deleted(lv_event_t* e)
{
    if (loader != NULL)
    {
        lv_timer_del(loader);
        loader = NULL;
    }
    skin_image_close(&thumbnail);
    for (uint32_t skin = 0; skin < SKIN_MAX; skin++)
    {
        lv_img_cache_invalidate_src(&images[skin]);
        heap_caps_free((void*)images[skin].data);
        images[skin].data = NULL;
    }
    overlay = NULL;
}

static void close_clicked(lv_event_t* e)
{
    if (overlay != NULL)
    {
        lv_obj_del_async(overlay);
    }
}

static void skin_clicked(lv_event_t* e)
{
    if (display_check_preset(opened_preset))
    {
        control_request_skin((uint8_t)(uintptr_t)lv_event_get_user_data(e));
    }
    close_clicked(e);
}

static lv_color_t get_color(const uint8_t* pixel)
{
    lv_color_t color;

    memcpy((void*)&color, pixel, sizeof(color));
    return color;
}

// takes the average of four pixels for each one, on the color of the cell. Without transparency it is drawn much faster
static lv_color_t* shrink(const uint8_t* pixels, const lv_img_header_t* from, const lv_img_header_t* to)
{
    lv_color_t* small = heap_caps_malloc(to->w * to->h * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    lv_color_t* next = small;

    for (uint32_t y = 0; (small != NULL) && (y < to->h); y++)
    {
        const uint8_t* row = &pixels[(y * (from->h - 1) / to->h) * from->w * LV_IMG_PX_SIZE_ALPHA_BYTE];
        const uint8_t* below = &row[from->w * LV_IMG_PX_SIZE_ALPHA_BYTE];

        for (uint32_t x = 0; x < to->w; x++)
        {
            uint32_t left = (x * (from->w - 1) / to->w) * LV_IMG_PX_SIZE_ALPHA_BYTE;
            uint32_t right = left + LV_IMG_PX_SIZE_ALPHA_BYTE;
            lv_color_t upper = lv_color_mix(get_color(&row[left]), get_color(&row[right]), LV_OPA_50);
            lv_color_t lower = lv_color_mix(get_color(&below[left]), get_color(&below[right]), LV_OPA_50);
            lv_color_t color = lv_color_mix(upper, lower, LV_OPA_50);

            *next++ = lv_color_mix(color, lv_color_hex(COLOR_PANEL), row[left + sizeof(color)]);
        }
    }
    return small;
}

static void load_next(lv_timer_t* timer)
{
    uint8_t skin = SkinOrder[next_position];
    lv_img_header_t header;
    lv_img_dsc_t* image = &images[skin];
    const uint8_t* pixels = skin_image_open(&thumbnail, skin, &header);

    if (pixels == NULL)
    {
        // the pictures are older than the firmware. The main screen shows this one too
        pixels = skin_image_open(&thumbnail, skin_get_older(skin), &header);
    }
    if (pixels != NULL)
    {
        image->header = header;
        image->header.cf = LV_IMG_CF_TRUE_COLOR;
        image->header.w = header.w * SMALL_WIDTH / FULL_WIDTH;
        image->header.h = header.h * SMALL_WIDTH / FULL_WIDTH;
        image->data_size = image->header.w * image->header.h * sizeof(lv_color_t);
        image->data = (const uint8_t*)shrink(pixels, &header, &image->header);
    }
    if (image->data != NULL)
    {
        lv_obj_t* picture = lv_img_create(cells[skin]);
        lv_img_set_src(picture, image);
        lv_obj_center(picture);
    }

    next_position++;
    if (next_position >= SkinOrderCount)
    {
        lv_timer_del(loader);
        loader = NULL;
        skin_image_close(&thumbnail);
    }
}

static void create_cell(lv_obj_t* list, uint8_t position)
{
    uint8_t skin = SkinOrder[position];
    lv_obj_t* cell = display_create_box(list, (position % COLUMNS) * CELL_WIDTH + GAP / 2, (position / COLUMNS) * CELL_HEIGHT + GAP / 2,
        CELL_WIDTH - GAP, CELL_HEIGHT - GAP);

    lv_obj_add_flag(cell, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(cell, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);
    lv_obj_set_style_border_width(cell, 0, LV_PART_MAIN);
    lv_obj_set_style_border_color(cell, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_set_style_radius(cell, CORNER_RADIUS, LV_PART_MAIN);
    lv_obj_add_event_cb(cell, skin_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)skin);
    cells[skin] = cell;
}

void display_skin_list_open(void)
{
    if (overlay != NULL)
    {
        return;
    }
    overlay = display_create_overlay(lv_layer_top());
    lv_obj_add_event_cb(overlay, list_deleted, LV_EVENT_DELETE, NULL);
    display_create_header(overlay, "Picture", close_clicked);

    lv_obj_t* automatic = display_create_header_button(overlay, "", "By name", HEADER_CLOSE_WIDTH, AUTOMATIC_WIDTH, skin_clicked);
    lv_obj_remove_event_cb(automatic, skin_clicked);
    lv_obj_add_event_cb(automatic, skin_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)SKIN_AUTOMATIC);

    lv_obj_t* list = display_create_box(overlay, SCREEN_MARGIN, HEADER_HEIGHT + 1, LV_HOR_RES - 2 * SCREEN_MARGIN, LV_VER_RES - HEADER_HEIGHT - 1);
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);

    uint8_t current = skin_get_merged(control_get_current_skin());
    opened_preset = control_get_current_preset_index();
    for (uint8_t position = 0; position < SkinOrderCount; position++)
    {
        create_cell(list, position);
    }
    lv_obj_set_style_border_width(cells[current], 2, LV_PART_MAIN);
    lv_obj_update_layout(list);
    lv_obj_scroll_to_view(cells[current], LV_ANIM_OFF);

    next_position = 0;
    loader = lv_timer_create(load_next, LOAD_PERIOD_MS, NULL);
}
