#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "esp_heap_caps.h"
#include "esp_partition.h"
#include "esp_rom_crc.h"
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

// Count completed LVGL refreshes, not touch samples or partial flushes.
static uint32_t opened_at, first_ms, scroll_start, scroll_frames, scroll_fps;
static bool scrolling, waiting_for_frame;
static void (*previous_monitor)(lv_disp_drv_t*, uint32_t, uint32_t);

// Filter only touches that start inside the grid. The header has its own buttons.
#define GRID_RELEASE_MS 80
#define GRID_TAP_SLOP 10
static lv_obj_t *grid;
static bool tracking_grid, cancel_selection;

void display_skin_list_filter_touch(lv_indev_data_t *data)
{
    static lv_point_t start, last;
    static uint32_t last_contact;
    if (!grid)
        return;

    if (data->state == LV_INDEV_STATE_PRESSED)
    {
        if (!tracking_grid)
        {
            if (!lv_obj_hit_test(grid, &data->point))
                return;
            tracking_grid = true;
            start = data->point;
            // LVGL stops inertia before dispatching PRESSED to the new item.
            cancel_selection = lv_obj_is_scrolling(grid);
        }
        last = data->point;
        last_contact = lv_tick_get();
        if (abs(last.y - start.y) >= GRID_TAP_SLOP || abs(last.x - start.x) >= GRID_TAP_SLOP)
            cancel_selection = true;
    }
    else if (tracking_grid)
    {
        // Once scrolling starts, release immediately to preserve flick velocity.
        if (!lv_obj_is_scrolling(grid) && !cancel_selection && lv_tick_elaps(last_contact) < GRID_RELEASE_MS)
        {
            data->point = last;
            data->state = LV_INDEV_STATE_PRESSED;
        }
        else
            tracking_grid = false;
    }
}

static void frame_ready(lv_disp_drv_t* driver, uint32_t elapsed, uint32_t pixels)
{
    if (waiting_for_frame)
    {
        first_ms = lv_tick_elaps(opened_at);
        waiting_for_frame = false;
    }
    if (scrolling)
    {
        scroll_frames++;
    }
    if (previous_monitor)
    {
        previous_monitor(driver, elapsed, pixels);
    }
}

static void track_scroll(lv_event_t* e)
{
    if (lv_event_get_code(e) == LV_EVENT_SCROLL_BEGIN)
    {
        if (!scrolling)
        {
            scrolling = true;
            scroll_start = lv_tick_get();
            scroll_frames = 0;
        }
    }
    else if (scrolling)
    {
        uint32_t duration = lv_tick_elaps(scroll_start);
        if (duration >= 100)
        {
            scroll_fps = scroll_frames * 1000 / duration;
        }
        scrolling = false;
    }
}

static void list_deleted(lv_event_t* e)
{
    lv_obj_get_disp(overlay)->driver->monitor_cb = previous_monitor;
    scrolling = false;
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
    grid = NULL;
    tracking_grid = cancel_selection = false;
    overlay = NULL;
}

static void close_clicked(lv_event_t* e)
{
    if (overlay != NULL)
    {
        lv_obj_del_async(overlay);
    }
}

static void choose_skin(uint8_t skin)
{
    if (display_check_preset(opened_preset))
    {
        control_request_skin(skin);
    }
    close_clicked(NULL);
}

static void skin_clicked(lv_event_t* e)
{
    uint8_t skin = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    if (skin == SKIN_AUTOMATIC || !cancel_selection)
        choose_skin(skin);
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

    lv_obj_add_flag(cell, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_style_bg_opa(cell, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(cell, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);
    lv_obj_set_style_border_width(cell, 0, LV_PART_MAIN);
    lv_obj_set_style_border_color(cell, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_set_style_radius(cell, CORNER_RADIUS, LV_PART_MAIN);
    lv_obj_add_event_cb(cell, skin_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)skin);
    cells[skin] = cell;
}

// ROW1 is optional. Older packs and other screen geometries use load_next().
#define ROW_WIDTH       776
#define ROW_BYTES       (ROW_WIDTH * CELL_HEIGHT * sizeof(lv_color_t))
#define CACHE_ROWS      8   // up to six visible, one on each side
#define ROW_COUNT       ((SKIN_MAX + COLUMNS - 1) / COLUMNS)
#define NO_ROW          255

typedef struct
{
    uint8_t ids[COLUMNS];
    uint32_t crc;
} tRowEntry;

typedef struct
{
    uint8_t number;
    lv_img_dsc_t image;
} tRow;

static const esp_partition_t* partition;
static tRowEntry entries[ROW_COUNT];
static size_t pixels_start;
static tRow cache[CACHE_ROWS];
static uint8_t row_count, selected;
static bool row_failed;
static uint32_t row_reads;

// Long-press the empty part of the header to see timings on the device.
static void show_stats(lv_event_t* e)
{
    char text[96];
    snprintf(text, sizeof(text), "%s  %lu ms   %lu fps   %lu reads",
        partition ? "Rows" : "Legacy", (unsigned long)first_ms, (unsigned long)scroll_fps, (unsigned long)row_reads);
#ifdef ESP_PLATFORM
    size_t length = strlen(text);
    snprintf(text + length, sizeof(text) - length, "\nPSRAM free   %lu KiB",
        (unsigned long)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
#endif
    display_toast(text);
}

static void release_rows(void)
{
    for (unsigned i = 0; i < CACHE_ROWS; i++)
    {
        lv_img_cache_invalidate_src(&cache[i].image);
        heap_caps_free((void*)cache[i].image.data);
        cache[i].image.data = NULL;
        cache[i].number = NO_ROW;
    }
    partition = NULL;
}

static bool prepare_cache(void)
{
    if (partition)
    {
        return true;
    }
    const esp_partition_t* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, 0x40, "skins");
    uint32_t info[14];
    row_count = (SkinOrderCount + COLUMNS - 1) / COLUMNS;
    if (ROW_WIDTH != CELL_WIDTH * COLUMNS || LV_VER_RES != 480 || !part ||
        esp_partition_read(part, 0, info, sizeof(info)) != ESP_OK ||
        memcmp(info, "TLZ4", 4) || info[2] != 1 || info[4] > 255 || info[6] > part->size ||
        memcmp(&info[8], "ROW1", 4) || info[12] != row_count || row_count > ROW_COUNT ||
        info[10] < 800 + info[4] * 16 || info[10] > info[6] ||
        info[6] - info[10] != row_count * (sizeof(tRowEntry) + ROW_BYTES) ||
        esp_partition_read(part, info[10], entries, row_count * sizeof(tRowEntry)) != ESP_OK)
    {
        return false;
    }
    // A firmware-only update may have changed the order or added pictures.
    for (unsigned i = 0; i < row_count * COLUMNS; i++)
    {
        if (entries[i / COLUMNS].ids[i % COLUMNS] != (i < SkinOrderCount ? SkinOrder[i] : NO_ROW))
        {
            return false;
        }
    }
    for (unsigned i = 0; i < CACHE_ROWS; i++)
    {
        lv_img_dsc_t* image = &cache[i].image;
        image->data = heap_caps_malloc(ROW_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!image->data)
        {
            release_rows();
            return false;
        }
        image->header.cf = LV_IMG_CF_TRUE_COLOR;
        image->header.w = ROW_WIDTH;
        image->header.h = CELL_HEIGHT;
        image->data_size = ROW_BYTES;
        cache[i].number = NO_ROW;
    }
    pixels_start = info[10] + row_count * sizeof(tRowEntry);
    partition = part;
    return true;
}

static void read_row(int number)
{
    if (number < 0 || number >= row_count || row_failed)
    {
        return;
    }
    tRow* row = &cache[number % CACHE_ROWS];
    if (row->number == number)
    {
        return;
    }
    lv_img_cache_invalidate_src(&row->image);
    row->number = NO_ROW;
    uint8_t* pixels = (uint8_t*)row->image.data;
    if (esp_partition_read(partition, pixels_start + number * ROW_BYTES, pixels, ROW_BYTES) != ESP_OK ||
        esp_rom_crc32_le(0, pixels, ROW_BYTES) != entries[number].crc)
    {
        row_failed = true;
        return;
    }
    row->number = number;
    row_reads++;
}

static void cover_rows(lv_event_t* e)
{
    lv_cover_check_info_t* info = lv_event_get_param(e);
    if (info->res != LV_COVER_RES_MASKED && !row_failed)
    {
        info->res = LV_COVER_RES_COVER;
    }
}

static void draw_rows(lv_event_t* e)
{
    lv_draw_ctx_t* draw = lv_event_get_draw_ctx(e);
    lv_area_t bounds;
    lv_obj_get_coords(lv_event_get_target(e), &bounds);
    lv_draw_img_dsc_t image;
    lv_draw_img_dsc_init(&image);
    // LVGL may refresh the screen in strips. Only visit intersecting rows.
    int first = LV_MAX(0, draw->clip_area->y1 - bounds.y1) / CELL_HEIGHT;
    int last = LV_MIN(row_count - 1, (draw->clip_area->y2 - bounds.y1) / CELL_HEIGHT);
    for (int n = first; n <= last; n++)
    {
        read_row(n);
        if (row_failed)
        {
            return;
        }
        lv_coord_t top = bounds.y1 + n * CELL_HEIGHT;
        lv_area_t area = {bounds.x1, top, bounds.x2, top + CELL_HEIGHT - 1};
        lv_draw_img(draw, &image, &area, &cache[n % CACHE_ROWS].image);
        if (n == selected / COLUMNS)
        {
            lv_draw_rect_dsc_t rect;
            lv_draw_rect_dsc_init(&rect);
            rect.bg_opa = LV_OPA_TRANSP;
            rect.border_width = 2;
            rect.border_color = lv_color_hex(COLOR_ACCENT);
            rect.radius = CORNER_RADIUS;
            area.x1 += selected % COLUMNS * CELL_WIDTH + GAP / 2;
            area.x2 = area.x1 + CELL_WIDTH - GAP - 1;
            area.y1 += GAP / 2;
            area.y2 -= GAP / 2;
            lv_draw_rect(draw, &rect, &area);
        }
    }
}

static void row_clicked(lv_event_t* e)
{
    if (cancel_selection)
        return;
    lv_point_t point;
    lv_area_t area;
    lv_indev_get_point(lv_indev_get_act(), &point);
    lv_obj_get_coords(lv_event_get_target(e), &area);
    int x = point.x - area.x1, y = point.y - area.y1;
    if (x < 0 || y < 0 || x >= ROW_WIDTH || x % CELL_WIDTH < GAP / 2 || x % CELL_WIDTH >= CELL_WIDTH - GAP / 2 ||
        y % CELL_HEIGHT < GAP / 2 || y % CELL_HEIGHT >= CELL_HEIGHT - GAP / 2)
    {
        return;
    }
    unsigned position = y / CELL_HEIGHT * COLUMNS + x / CELL_WIDTH;
    if (position < SkinOrderCount)
    {
        choose_skin(SkinOrder[position]);
    }
}

static void legacy_list(lv_obj_t* list, uint8_t current)
{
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

// Warm the adjacent rows outside the draw callback, at most one per tick.
static void prefetch(lv_timer_t* timer)
{
    lv_obj_t* list = timer->user_data;
    if (row_failed)
    {
        lv_timer_del(loader);
        loader = NULL;
        lv_obj_clean(list);
        release_rows();
        legacy_list(list, SkinOrder[selected]);
        return;
    }
    int top = lv_obj_get_scroll_y(list);
    int above = top / CELL_HEIGHT - 1;
    int below = (top + lv_obj_get_height(list) - 1) / CELL_HEIGHT + 1;
    uint32_t before = row_reads;
    read_row(below);
    if (before == row_reads)
    {
        read_row(above);
    }
}

static void open_rows(lv_obj_t* list, uint8_t current)
{
    selected = 0;
    for (unsigned i = 0; i < SkinOrderCount; i++)
    {
        if (SkinOrder[i] == current)
        {
            selected = i;
            break;
        }
    }
    row_failed = false;
    lv_obj_t* content = display_create_box(list, 0, 0, ROW_WIDTH, row_count * CELL_HEIGHT);
    lv_obj_add_flag(content, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_add_event_cb(content, cover_rows, LV_EVENT_COVER_CHECK, NULL);
    lv_obj_add_event_cb(content, draw_rows, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(content, row_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_update_layout(list);
    int bottom = (selected / COLUMNS + 1) * CELL_HEIGHT;
    lv_obj_scroll_to_y(list, LV_MAX(0, bottom - lv_obj_get_height(list)), LV_ANIM_OFF);
    loader = lv_timer_create(prefetch, 16, list);
}

void display_skin_list_open(void)
{
    if (overlay != NULL)
    {
        return;
    }
    opened_at = lv_tick_get();
    first_ms = scroll_fps = 0;
    waiting_for_frame = true;
    // LVGL always repaints the active screen behind lv_layer_top(). Place
    // an opaque list on that screen so covered controls are skipped.
    bool cached = prepare_cache();
    overlay = display_create_overlay(cached ? lv_scr_act() : lv_layer_top());
    lv_obj_set_style_bg_opa(overlay, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_pos(overlay, 0, 0);
    previous_monitor = lv_obj_get_disp(overlay)->driver->monitor_cb;
    lv_obj_get_disp(overlay)->driver->monitor_cb = frame_ready;
    lv_obj_add_event_cb(overlay, show_stats, LV_EVENT_LONG_PRESSED, NULL);
    lv_obj_add_event_cb(overlay, list_deleted, LV_EVENT_DELETE, NULL);
    display_create_header(overlay, "Picture", close_clicked);

    lv_obj_t* automatic = display_create_header_button(overlay, "", "By name", HEADER_CLOSE_WIDTH, AUTOMATIC_WIDTH, skin_clicked);
    lv_obj_remove_event_cb(automatic, skin_clicked);
    lv_obj_add_event_cb(automatic, skin_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)SKIN_AUTOMATIC);

    lv_obj_t* list = display_create_box(overlay, SCREEN_MARGIN, HEADER_HEIGHT + 1, LV_HOR_RES - 2 * SCREEN_MARGIN, LV_VER_RES - HEADER_HEIGHT - 1);
    grid = list;
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);

    uint8_t current = skin_get_merged(control_get_current_skin());
    opened_preset = control_get_current_preset_index();
    row_reads = 0;
    if (cached)
    {
        open_rows(list, current);
    }
    else
    {
        legacy_list(list, current);
    }
    lv_obj_add_event_cb(list, track_scroll, LV_EVENT_SCROLL_BEGIN, NULL);
    lv_obj_add_event_cb(list, track_scroll, LV_EVENT_SCROLL_END, NULL);
}
