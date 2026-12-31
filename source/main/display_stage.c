#include "sdkconfig.h"


#include "lvgl.h"
#include "screens.h"
#include "display_skin.h"
#include "display_stage.h"
#include "display_widgets.h"

#define COLOR_CABLE             0x6E6E6E
#define CABLE_WIDTH             3
#define FRAME_WIDTH             3
#define FRAME_GAP               2
#define TEXT_MARGIN             7           // letters move closer together to keep it free
#define NAME_WITH_DETAIL        13          // how far the name moves up

// percent, the same for all that are off
#define OFF_SATURATION          22
#define OFF_BRIGHTNESS          20
#define COLOR_GLOBAL            0x606060

// entry of the cabinet list
#define CABINET_DISABLED        2

typedef enum
{
    LAMP_NONE,
    LAMP_ALWAYS_ON,
    LAMP_FROM_SWITCH,
    LAMP_FROM_CABINET
} tLamp;

typedef struct
{
    const char* name;
    tFinish finish;
    uint32_t lit_color;         // when it is on, bright enough for black text
    tLamp lamp;
    lv_obj_t** enable_switch;
} tStage;

// The EQ has no enable parameter
static const tStage Stages[STAGE_COUNT] =
{
    [STAGE_GATE] = {"Gate", FINISH_GATE, 0x35D85E, LAMP_FROM_SWITCH, &objects.ui_noise_gate_switch},
    [STAGE_COMP] = {"Comp", FINISH_COMP, 0x46A0FF, LAMP_FROM_SWITCH, &objects.ui_compressor_enable_switch},
    [STAGE_AMP] = {"Amp", FINISH_AMP, 0xFFC83C, LAMP_FROM_SWITCH, &objects.ui_amp_enable_switch},
    [STAGE_EQ] = {"EQ", FINISH_EQ, 0xB8CCE0, LAMP_ALWAYS_ON, NULL},
    [STAGE_MOD] = {"Mod", FINISH_MOD, 0xC282FF, LAMP_FROM_SWITCH, &objects.ui_modulation_enable_switch},
    [STAGE_DELAY] = {"Delay", FINISH_DELAY, 0xFF7F2A, LAMP_FROM_SWITCH, &objects.ui_delay_enable_switch},
    [STAGE_REVERB] = {"Reverb", FINISH_REVERB, 0x1FDCDC, LAMP_FROM_SWITCH, &objects.ui_reverb_enable_switch},
    [STAGE_CAB] = {"Cab", FINISH_AMP, 0xFFC83C, LAMP_FROM_CABINET, NULL},
    [STAGE_GLOBAL] = {"Global", FINISH_GLOBAL, COLOR_GLOBAL, LAMP_NONE, NULL},
};

lv_obj_t* display_stage_enable_switch(tStageId id)
{
    return Stages[id].enable_switch ? *Stages[id].enable_switch : NULL;
}

bool display_stage_is_on(tStageId id)
{
    switch (Stages[id].lamp)
    {
        case LAMP_ALWAYS_ON:
            return true;

        case LAMP_FROM_SWITCH:
            return lv_obj_has_state(*Stages[id].enable_switch, LV_STATE_CHECKED);

        case LAMP_FROM_CABINET:
            return lv_dropdown_get_selected(objects.ui_cabinet_model_dropdown) != CABINET_DISABLED;

        case LAMP_NONE:
        default:
            return false;
    }
}

// The Post switches move effects behind the amplifier. The main screen shows this order
uint32_t display_stage_get_order(uint8_t* stages)
{
    bool is_gate_post = lv_obj_has_state(objects.ui_noise_gate_post_switch, LV_STATE_CHECKED);
    bool is_comp_post = lv_obj_has_state(objects.ui_compressor_post_switch, LV_STATE_CHECKED);
    bool is_eq_post = lv_obj_has_state(objects.ui_eq_post_switch, LV_STATE_CHECKED);
    bool is_mod_post = lv_obj_has_state(objects.ui_modulation_post_switch, LV_STATE_CHECKED);
    bool is_delay_post = lv_obj_has_state(objects.ui_delay_post_switch, LV_STATE_CHECKED);
    bool is_reverb_post = lv_obj_has_state(objects.ui_reverb_post_switch, LV_STATE_CHECKED);
    const struct
    {
        uint8_t stage;
        bool is_here;
    } places[] =
    {
        {STAGE_GATE, !is_gate_post}, {STAGE_COMP, !is_comp_post}, {STAGE_MOD, !is_mod_post},
        {STAGE_DELAY, !is_delay_post}, {STAGE_EQ, !is_eq_post}, {STAGE_AMP, true}, {STAGE_CAB, true},
        {STAGE_EQ, is_eq_post}, {STAGE_GATE, is_gate_post}, {STAGE_COMP, is_comp_post},
        {STAGE_REVERB, !is_reverb_post}, {STAGE_MOD, is_mod_post}, {STAGE_DELAY, is_delay_post},
        {STAGE_REVERB, is_reverb_post}
    };

    uint32_t count = 0;

    for (uint32_t index = 0; index < sizeof(places) / sizeof(places[0]); index++)
    {
        if (places[index].is_here)
        {
            stages[count++] = places[index].stage;
        }
    }
    return count;
}

static void draw_box(lv_draw_ctx_t* draw, const lv_area_t* area, lv_color_t color, lv_coord_t radius)
{
    lv_draw_rect_dsc_t box;

    lv_draw_rect_dsc_init(&box);
    box.bg_color = color;
    box.radius = radius;
    lv_draw_rect(draw, &box, area);
}

static void draw_glow(lv_draw_ctx_t* draw, const lv_area_t* tile, uint32_t color)
{
    lv_draw_rect_dsc_t glow;

    lv_draw_rect_dsc_init(&glow);
    glow.bg_opa = LV_OPA_TRANSP;
    glow.shadow_color = lv_color_hex(color);
    glow.shadow_width = GLOW_WIDTH;
    glow.shadow_opa = GLOW_OPACITY;
    lv_draw_rect(draw, &glow, tile);
}

static void draw_frame(lv_draw_ctx_t* draw, const lv_area_t* tile)
{
    lv_draw_rect_dsc_t frame;
    lv_area_t around = *tile;

    lv_area_increase(&around, FRAME_WIDTH, FRAME_WIDTH);
    lv_draw_rect_dsc_init(&frame);
    frame.bg_opa = LV_OPA_TRANSP;
    frame.border_color = lv_color_hex(COLOR_TEXT);
    frame.border_width = FRAME_WIDTH;
    frame.radius = CORNER_RADIUS;
    lv_draw_rect(draw, &frame, &around);

    // keeps it apart from a lit tile
    frame.border_color = lv_color_hex(COLOR_CHAIN);
    frame.border_width = FRAME_GAP;
    lv_draw_rect(draw, &frame, tile);
}

static void draw_text(lv_draw_ctx_t* draw, const char* text, const lv_font_t* font, const lv_area_t* tile, lv_coord_t shift, uint32_t color)
{
    lv_draw_label_dsc_t label;
    lv_point_t size;
    lv_coord_t top;

    lv_draw_label_dsc_init(&label);
    label.font = font;
    label.color = lv_color_hex(color);
    label.align = LV_TEXT_ALIGN_CENTER;
    lv_txt_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    label.letter_space = (size.x > lv_area_get_width(tile) - 2 * TEXT_MARGIN) ? -1 : 0;
    top = (tile->y1 + tile->y2 - font->line_height) / 2 + 1 + shift;
    lv_area_t line = {tile->x1, top, tile->x2, top + font->line_height - 1};
    lv_draw_label(draw, &label, &line, text, NULL);
}

// All have the same shape. An effect that is on is lit in its color, one that is off is grey with a hint of it
static lv_color_t get_tile_color(const tStage* stage, bool is_on)
{
    if (is_on)
    {
        return lv_color_hex(stage->lit_color);
    }
    lv_color_hsv_t color = lv_color_to_hsv(lv_color_hex(display_skin_get_color(stage->finish)));
    return lv_color_hsv_to_rgb(color.h, OFF_SATURATION, OFF_BRIGHTNESS);
}

void display_stage_draw(lv_draw_ctx_t* draw, tStageId id, const lv_area_t* tile, bool is_selected, const char* detail)
{
    const tStage* stage = &Stages[id];
    bool is_on = (stage->lamp == LAMP_NONE) || display_stage_is_on(id);
    uint32_t text_color = COLOR_SOFT;
    bool has_detail = (detail != NULL) && (detail[0] != 0);
    lv_coord_t shift = has_detail ? NAME_WITH_DETAIL : 0;

    if (is_on)
    {
        text_color = (stage->lamp == LAMP_NONE) ? COLOR_TEXT : COLOR_ON_LIGHT;
    }

    if (is_on && (stage->lamp != LAMP_NONE))
    {
        draw_glow(draw, tile, stage->lit_color);
    }
    draw_box(draw, tile, get_tile_color(stage, is_on), CORNER_RADIUS);
    draw_text(draw, stage->name, (detail != NULL) ? &ui_font_korean_24 : &ui_font_korean_20, tile, -shift, text_color);
    if (has_detail)
    {
        draw_text(draw, detail, &ui_font_16, tile, shift, text_color);
    }
    if (is_selected)
    {
        draw_frame(draw, tile);
    }
}

void display_stage_draw_letter(lv_draw_ctx_t* draw, tStageId id, const lv_area_t* area, bool is_on)
{
    const char letter[] = {Stages[id].name[0], 0};

    draw_box(draw, area, get_tile_color(&Stages[id], is_on), CORNER_RADIUS);
    draw_text(draw, letter, &ui_font_16, area, 0, is_on ? COLOR_ON_LIGHT : COLOR_MUTED);
}

void display_stage_draw_background(lv_draw_ctx_t* draw, const lv_area_t* area, lv_coord_t cable_end)
{
    lv_coord_t middle = (area->y1 + area->y2) / 2;
    lv_area_t cable = {area->x1, middle - CABLE_WIDTH / 2, cable_end, middle + CABLE_WIDTH / 2};

    draw_box(draw, area, lv_color_hex(COLOR_CHAIN), 0);
    draw_box(draw, &cable, lv_color_hex(COLOR_CABLE), 0);
}
