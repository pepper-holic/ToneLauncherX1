#include "sdkconfig.h"

#include <stdint.h>
#include "lvgl.h"
#include "control.h"
#include "display.h"
#include "setlist.h"
#include "display_korean.h"
#include "display_setlist_rows.h"
#include "display_song.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "fonts/ui_fonts.h"

#define ROW_PADDING             4
#define NUMBER_WIDTH            44
#define KEY_WIDTH               52
#define KEYS                    3
#define HINT_TOP                150
#define MAX_ROWS                14
#define NO_SONG                 (-1)

typedef struct
{
    lv_obj_t* box;
    lv_obj_t* number;
    lv_obj_t* name;
    lv_obj_t* values;                       // NULL on a screen without a second line
    lv_obj_t* up;
    lv_obj_t* down;
    int song;
} tSongRow;

static tSongRow rows[MAX_ROWS];
static int row_count;
static lv_obj_t* list;
static lv_obj_t* hint;
static lv_obj_t* bottom;                    // makes the list as high as all songs
static void (*changed)(void);

static bool is_strip(void)
{
#ifdef HAS_WS349_UI
    return ws349_active();
#else
    return false;
#endif
}

static const lv_font_t* get_name_font(void)
{
#ifdef HAS_WS349_UI
    if (ws349_active()) return &strip_compact;
#endif
    return &ui_font_korean_24;
}

static void set_font(lv_obj_t* label, const lv_font_t* font)
{
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_height(label, font->line_height);
}

static lv_obj_t* create_text(lv_obj_t* box, const char* text, lv_coord_t x, lv_coord_t width, uint32_t color)
{
    lv_obj_t* label = lv_label_create(box);
    const lv_font_t* font = get_name_font();

    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_label_set_text(label, text);
    lv_obj_set_width(label, width);
    set_font(label, font);
    lv_obj_set_pos(label, x, (SETLIST_ROW_HEIGHT - font->line_height) / 2);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    return label;
}

static lv_obj_t* create_box(lv_obj_t* column, lv_coord_t y, lv_coord_t width)
{
    lv_obj_t* box = display_create_box(column, 0, y, width, SETLIST_ROW_HEIGHT);

    lv_obj_set_style_border_width(box, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(box, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_color(box, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);
    return box;
}

lv_obj_t* display_setlist_create_row(lv_obj_t* column, uint8_t index, lv_coord_t width, int number, uint8_t preset, lv_coord_t free_width)
{
    char text[MAX_PRESET_NAME_LENGTH];
    lv_obj_t* box = create_box(column, index * SETLIST_ROW_HEIGHT, width);

    lv_snprintf(text, sizeof(text), "%d", number);
    create_text(box, text, SCREEN_MARGIN, NUMBER_WIDTH, COLOR_MUTED);
    control_get_preset_name(preset, text);
    create_text(box, text, SCREEN_MARGIN + NUMBER_WIDTH, width - free_width - NUMBER_WIDTH - SCREEN_MARGIN, COLOR_TEXT);
    return box;
}

static uint8_t get_song(lv_obj_t* box)
{
    return (uint8_t)((tSongRow*)lv_obj_get_user_data(box))->song;
}

static void song_clicked(lv_event_t* e)
{
    display_song_open(get_song(lv_event_get_current_target(e)), changed);
}

static void up_clicked(lv_event_t* e)
{
    setlist_swap_with_next(get_song(lv_obj_get_parent(lv_event_get_current_target(e))) - 1);
    changed();
}

static void down_clicked(lv_event_t* e)
{
    setlist_swap_with_next(get_song(lv_obj_get_parent(lv_event_get_current_target(e))));
    changed();
}

static void remove_clicked(lv_event_t* e)
{
    setlist_remove(get_song(lv_obj_get_parent(lv_event_get_current_target(e))));
    changed();
}

static lv_obj_t* create_key(lv_obj_t* box, const char* symbol, lv_coord_t x, lv_event_cb_t callback)
{
    lv_obj_t* key = lv_btn_create(box);

    lv_obj_remove_style_all(key);
    display_style_flat(key);
    lv_obj_set_size(key, KEY_WIDTH, SETLIST_ROW_HEIGHT);
    lv_obj_set_pos(key, x, 0);
    lv_obj_add_event_cb(key, callback, LV_EVENT_CLICKED, NULL);
    lv_obj_t* label = display_create_label(key, symbol, COLOR_SOFT);
#ifdef HAS_WS349_UI
    if (ws349_active()) lv_obj_set_style_text_font(label, &strip_small, 0);
#endif
    lv_obj_center(label);
    return key;
}

static void create_song_row(tSongRow* row, lv_coord_t width)
{
    lv_coord_t keys_left = width - KEYS * KEY_WIDTH;
    lv_coord_t text_left = SCREEN_MARGIN + NUMBER_WIDTH;

    *row = (tSongRow){.box = create_box(list, 0, width), .song = NO_SONG};
    lv_obj_set_user_data(row->box, row);
    row->number = create_text(row->box, "", SCREEN_MARGIN, NUMBER_WIDTH, COLOR_MUTED);
    row->name = create_text(row->box, "", text_left, keys_left - text_left, COLOR_TEXT);
    if (!is_strip())
    {
        row->values = create_text(row->box, "", text_left, keys_left - text_left, COLOR_MUTED);
        set_font(row->values, &ui_font_korean_20);
        lv_obj_set_y(row->values, SETLIST_ROW_HEIGHT - ui_font_korean_20.line_height - ROW_PADDING);
        lv_obj_set_y(row->name, ROW_PADDING);
        lv_obj_add_flag(row->box, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(row->box, song_clicked, LV_EVENT_CLICKED, NULL);
        lv_obj_set_style_bg_opa(row->box, LV_OPA_20, LV_PART_MAIN | LV_STATE_PRESSED);
        lv_obj_set_style_bg_color(row->box, lv_color_hex(COLOR_TEXT), LV_PART_MAIN | LV_STATE_PRESSED);
    }
    row->up = create_key(row->box, LV_SYMBOL_UP, keys_left, up_clicked);
    row->down = create_key(row->box, LV_SYMBOL_DOWN, keys_left + KEY_WIDTH, down_clicked);
    create_key(row->box, LV_SYMBOL_CLOSE, keys_left + 2 * KEY_WIDTH, remove_clicked);
}

static void show_object(lv_obj_t* object, bool is_visible)
{
    if (is_visible)
    {
        lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    }
}

// two lines: the title or the preset, and what else belongs to the song
static void show_texts(tSongRow* row, const tSetlistSong* song)
{
    char name[MAX_PRESET_NAME_LENGTH];
    char values[48];
    char text[sizeof(name) + sizeof(values) + 8];
    bool has_title = song->title[0] != 0;

    control_get_preset_name(song->preset, name);
    display_set_text(row->name, has_title ? song->title : name);
    if (row->values == NULL)
    {
        return;
    }

    // only the smaller size has all letters
    set_font(row->name, has_title ? &ui_font_korean_20 : &ui_font_korean_24);
    display_song_describe(song, values, sizeof(values));
    if (has_title)
    {
        lv_snprintf(text, sizeof(text), "%s%s%s", values, (values[0] != 0) ? " \xC2\xB7 " : "", name);
    }
    else
    {
        lv_snprintf(text, sizeof(text), "%s", (values[0] != 0) ? values : "+ Scene, Boost, BPM");
    }
    display_set_text(row->values, text);
}

static void show_song(tSongRow* row, int index, int count)
{
    tSetlistSong song;
    char number[8];
    bool is_current = setlist_is_started() && (index == setlist_get_position());

    bool is_visible = (index < count) && setlist_get_song((uint8_t)index, &song);
    show_object(row->box, is_visible);
    row->song = is_visible ? index : NO_SONG;
    if (!is_visible)
    {
        return;
    }

    lv_obj_set_y(row->box, index * SETLIST_ROW_HEIGHT);
    lv_snprintf(number, sizeof(number), "%d", index + 1);
    display_set_text(row->number, number);
    lv_obj_set_style_text_color(row->number, lv_color_hex(is_current ? COLOR_ACCENT : COLOR_MUTED), LV_PART_MAIN);
    lv_obj_set_style_text_color(row->name, lv_color_hex(is_current ? COLOR_ACCENT : COLOR_TEXT), LV_PART_MAIN);
    show_texts(row, &song);
    show_object(row->up, index > 0);
    show_object(row->down, index + 1 < count);
}

static void show_rows(bool is_changed)
{
    int count = setlist_get_count();
    int first = LV_MAX(lv_obj_get_scroll_y(list), 0) / SETLIST_ROW_HEIGHT;

    for (int index = first; index < first + row_count; index++)
    {
        tSongRow* row = &rows[index % row_count];

        if (is_changed || (row->song != ((index < count) ? index : NO_SONG)))
        {
            show_song(row, index, count);
        }
    }
}

static void list_scrolled(lv_event_t* e)
{
    show_rows(false);
}

static void create_hint(lv_coord_t width)
{
    hint = display_create_label(list, "Tap the presets on the right\nin the order you play them.", COLOR_SOFT);
    lv_obj_set_width(hint, width);
    lv_obj_set_y(hint, HINT_TOP);
#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        lv_obj_set_style_text_font(hint, &strip_small, 0);
        lv_obj_center(hint);
    }
#endif
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
}

void display_setlist_rows_create(lv_obj_t* column, lv_coord_t width, void (*on_changed)(void))
{
    list = column;
    changed = on_changed;
    // one more, as the first and the last one can be visible in part
    row_count = LV_MIN((LV_VER_RES - SETLIST_ROWS_TOP + SETLIST_ROW_HEIGHT - 1) / SETLIST_ROW_HEIGHT + 1, MAX_ROWS);
    create_hint(width);
    bottom = display_create_box(list, 0, 0, 1, 1);
    for (int index = 0; index < row_count; index++)
    {
        create_song_row(&rows[index], width);
    }
    lv_obj_add_event_cb(list, list_scrolled, LV_EVENT_SCROLL, NULL);
}

void display_setlist_rows_show(void)
{
    int count = setlist_get_count();
    lv_coord_t scroll = lv_obj_get_scroll_y(list);

    show_object(hint, count == 0);
    show_object(bottom, count > 0);
    lv_obj_set_y(bottom, count * SETLIST_ROW_HEIGHT - 1);
    show_rows(true);
    lv_obj_update_layout(list);
    // the list can be shorter now
    lv_obj_scroll_to_y(list, scroll, LV_ANIM_OFF);
    show_rows(false);
}
