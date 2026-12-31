#include "sdkconfig.h"


#include "lvgl.h"
#include "display_korean.h"
#include "display_scene_card.h"
#include "display_stage.h"
#include "display_widgets.h"
#include "display_ws349.h"

#define CHIPS_HEIGHT            90          // from here on there are signs of the effects at the lower edge
#define CHIP_HEIGHT             22
#define CHIP_WIDTH              26
#define CHIP_GAP                4
#define CHIP_MARGIN             6
#define SHORT_SHIFT             15          // of the name and the status from the middle

typedef struct
{
    uint32_t head;
    uint32_t edge;
    uint32_t name;
    uint32_t status;
} tCardColors;

static const tCardColors CardColors[] =
{
    [CARD_EMPTY] = {COLOR_DARK_PANEL, COLOR_LINE, COLOR_MUTED, COLOR_MUTED},
    [CARD_READY] = {COLOR_BUTTON, COLOR_EDGE, COLOR_TEXT, COLOR_SOFT},
    [CARD_LIT] = {COLOR_ACCENT, COLOR_ACCENT, COLOR_ON_LIGHT, COLOR_ON_LIGHT},
};

// only what can be switched, with the first letter
static void draw_chips(lv_event_t* e)
{
    static const uint8_t order[] = {STAGE_GATE, STAGE_COMP, STAGE_MOD, STAGE_DELAY, STAGE_REVERB};
    const lv_obj_t* obj = lv_event_get_target(e);
    const tSceneCard* card = lv_event_get_user_data(e);
    lv_coord_t count = sizeof(order);
    lv_coord_t left = obj->coords.x1 + (lv_area_get_width(&obj->coords) - count * CHIP_WIDTH - (count - 1) * CHIP_GAP) / 2;

    for (lv_coord_t index = 0; index < count; index++)
    {
        lv_coord_t x = left + index * (CHIP_WIDTH + CHIP_GAP);
        lv_area_t chip = {x, obj->coords.y1, x + CHIP_WIDTH - 1, obj->coords.y2};

        display_stage_draw_letter(lv_event_get_draw_ctx(e), order[index], &chip, (card->effects & (1u << order[index])) != 0);
    }
}

static void create_chips(tSceneCard* card, lv_coord_t width, lv_coord_t height)
{
    card->chips = display_create_box(card->box, 0, height - CHIP_HEIGHT - CHIP_MARGIN, width, CHIP_HEIGHT);
    lv_obj_add_event_cb(card->chips, draw_chips, LV_EVENT_DRAW_MAIN, card);
}

void display_scene_card_create(tSceneCard* card, lv_obj_t* parent, const char* name, lv_coord_t x, lv_coord_t width, lv_coord_t height,
    bool has_effects)
{
    bool strip = false;
#ifdef HAS_WS349_UI
    strip = ws349_active() && height >= strip_y(100);
#endif
    bool has_chips = has_effects && (height >= CHIPS_HEIGHT) && !strip;
    lv_coord_t head_height = has_chips ? height - CHIP_HEIGHT - 2 * CHIP_MARGIN : height;

    *card = (tSceneCard){0};
    card->box = display_create_box(parent, x, 0, width, height);
    display_style_sunken(card->box);
    lv_obj_add_flag(card->box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_pad_top(card->box, PRESS_DEPTH, LV_PART_MAIN | LV_STATE_PRESSED);

    // the frame lies around the card, so it takes no room
    lv_obj_set_style_outline_width(card->box, 1, LV_PART_MAIN);
    card->head = display_create_box(card->box, 0, 0, width, head_height);
    lv_obj_set_style_bg_opa(card->head, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(card->head, CORNER_RADIUS, LV_PART_MAIN);

    card->name = lv_label_create(card->head);
    lv_label_set_text(card->name, name);
    lv_obj_set_style_text_font(card->name, (height >= CHIPS_HEIGHT) ? &ui_font_30 : &ui_font_korean_24, LV_PART_MAIN);
    lv_obj_align(card->name, LV_ALIGN_CENTER, 0, -SHORT_SHIFT + 2);

    card->status = display_create_label(card->box, "", COLOR_SOFT);
    lv_obj_set_style_text_font(card->status, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_align(card->status, LV_ALIGN_TOP_MID, 0, head_height / 2 + 3);
#ifdef HAS_WS349_UI
    if (strip)
    {
        lv_obj_set_style_text_font(card->name, &strip_large, 0);
        lv_obj_set_style_text_font(card->status, &strip_small, 0);
        lv_obj_align(card->name, LV_ALIGN_CENTER, 0, -strip_y(15));
        lv_obj_align(card->status, LV_ALIGN_CENTER, 0, strip_y(19));
    }
#endif
    if (has_chips)
    {
        create_chips(card, width, height);
    }
}

static void show_colors(const tSceneCard* card, tCardState state)
{
    const tCardColors* colors = &CardColors[state];
    lv_color_t head = lv_color_hex(colors->head);

    // drawing it again takes time, so only after a change
    if (lv_obj_get_style_bg_color(card->head, LV_PART_MAIN).full == head.full)
    {
        return;
    }
    lv_obj_set_style_bg_color(card->head, head, LV_PART_MAIN);
    lv_obj_set_style_outline_color(card->box, lv_color_hex(colors->edge), LV_PART_MAIN);
    lv_obj_set_style_text_color(card->name, lv_color_hex(colors->name), LV_PART_MAIN);
    lv_obj_set_style_text_color(card->status, lv_color_hex(colors->status), LV_PART_MAIN);
    display_style_glow(card->box, state == CARD_LIT);
}

static void show_effects(tSceneCard* card, tCardState state, uint32_t effects)
{
    display_set_hidden(card->chips, state == CARD_EMPTY);
    if (card->effects != effects)
    {
        card->effects = effects;
        lv_obj_invalidate(card->chips);
    }
}

void display_scene_card_show(tSceneCard* card, tCardState state, const char* status, uint32_t effects)
{
    show_colors(card, state);
    display_set_text(card->status, status);
    if (card->chips != NULL)
    {
        show_effects(card, state, effects);
    }
}
