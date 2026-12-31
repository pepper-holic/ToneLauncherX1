#include "sdkconfig.h"


#include <stdio.h>
#include <math.h>
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "tonex_params.h"
#include "usb_comms.h"
#include "display_cabinet.h"
#include "display_mic_field.h"
#include "display_param.h"
#include "display_help.h"
#include "display_widgets.h"
#include "display_ws349.h"
#include "fonts/ui_fonts.h"

#define MIC_TYPE_COUNT          3
#define FIELD_LEFT              12
#define FIELD_TOP               (HEADER_HEIGHT + 12)
#define MIC_GROUP_HEIGHT        112
#define BLEND_TOP               (FIELD_TOP + 2 * MIC_GROUP_HEIGHT + 8)
#define TYPE_HEIGHT             48
#define PANEL_LEFT              580
#define PANEL_WIDTH             208

typedef struct
{
    uint16_t type_param;
    uint32_t color;
    lv_obj_t* type_label;
    lv_obj_t* position_label;
} tMicControls;

static const char* const TypeNames[MIC_TYPE_COUNT] = {"Condenser", "Dynamic", "Ribbon"};

static tMicControls Controls[MIC_COUNT] =
{
    {.type_param = TONEX_PARAM_VIR_MIC_1, .color = COLOR_ACCENT},
    {.type_param = TONEX_PARAM_VIR_MIC_2, .color = COLOR_SECOND},
};

static lv_obj_t* overlay = NULL;
static lv_obj_t* notice;

static void type_clicked(lv_event_t* e)
{
    const tMicControls* mic = lv_event_get_user_data(e);
    float type;

    if (display_param_get(mic->type_param, &type))
    {
        usb_modify_parameter(mic->type_param, ((int32_t)type + 1) % MIC_TYPE_COUNT);
    }
}

static void create_mic_controls(tMicControls* mic, uint8_t number, lv_coord_t y)
{
    lv_obj_t* name = lv_label_create(overlay);
    lv_label_set_text_fmt(name, "Mic %d", number);
    lv_obj_set_style_text_font(name, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(name, lv_color_hex(mic->color), LV_PART_MAIN);
    lv_obj_set_pos(name, PANEL_LEFT, y);

    lv_obj_t* button = display_create_button(overlay, "", PANEL_WIDTH, TYPE_HEIGHT, type_clicked);
    lv_obj_remove_event_cb(button, type_clicked);
    lv_obj_add_event_cb(button, type_clicked, LV_EVENT_CLICKED, mic);
    lv_obj_set_pos(button, PANEL_LEFT, y + 32);

    // a field to choose from, the next one with each touch
    lv_obj_set_style_bg_color(button, lv_color_hex(COLOR_DARK_PANEL), LV_PART_MAIN);
    lv_obj_align(lv_obj_get_child(button, 0), LV_ALIGN_LEFT_MID, SCREEN_MARGIN, 0);
    lv_obj_set_style_text_font(lv_obj_get_child(button, 0), &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_t* arrow = display_create_label(button, LV_SYMBOL_RIGHT, COLOR_MUTED);
    lv_obj_set_style_text_font(arrow, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, -SCREEN_MARGIN, 0);
    mic->type_label = lv_obj_get_child(button, 0);

    mic->position_label = lv_label_create(overlay);
    lv_obj_set_style_text_font(mic->position_label, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(mic->position_label, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_align(mic->position_label, LV_ALIGN_TOP_RIGHT, -SCREEN_MARGIN, y);
}

static void create_fader_end(const char* text, uint32_t color, lv_align_t align, lv_coord_t x)
{
    lv_obj_t* label = lv_label_create(overlay);

    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &ui_font_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_align(label, align, x, BLEND_TOP + 80);
}

static void create_blend(void)
{
    static const lv_style_selector_t parts[] = {LV_PART_MAIN, LV_PART_INDICATOR, LV_PART_KNOB};
    tParamSlider blend = display_param_create(overlay, TONEX_PARAM_VIR_BLEND, "");
    lv_obj_t* name = lv_label_create(overlay);

    lv_label_set_text(name, "Blend");
    lv_obj_set_style_text_font(name, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(name, lv_color_hex(COLOR_CREAM), LV_PART_MAIN);
    lv_obj_set_pos(name, PANEL_LEFT, BLEND_TOP);

    lv_obj_set_style_text_font(blend.label, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(blend.label, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_align(blend.label, LV_ALIGN_TOP_RIGHT, -SCREEN_MARGIN, BLEND_TOP);

    create_fader_end("Mic 1", COLOR_ACCENT, LV_ALIGN_TOP_LEFT, PANEL_LEFT);
    create_fader_end("Mic 2", COLOR_SECOND, LV_ALIGN_TOP_RIGHT, -SCREEN_MARGIN);

    // a fader
    lv_obj_set_size(blend.slider, PANEL_WIDTH - 24, 8);
    lv_obj_set_pos(blend.slider, PANEL_LEFT + 12, BLEND_TOP + 50);
    lv_obj_set_ext_click_area(blend.slider, 18);
    lv_slider_set_mode(blend.slider, LV_SLIDER_MODE_SYMMETRICAL);
    lv_obj_set_style_bg_color(blend.slider, lv_color_hex(COLOR_BUTTON), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(blend.slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(blend.slider, lv_color_hex(COLOR_CREAM), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(blend.slider, lv_color_hex(COLOR_CREAM), LV_PART_KNOB);
    lv_obj_set_style_pad_ver(blend.slider, 12, LV_PART_KNOB);
    lv_obj_set_style_pad_hor(blend.slider, 5, LV_PART_KNOB);
    for (uint8_t index = 0; index < sizeof(parts) / sizeof(parts[0]); index++)
    {
        lv_obj_set_style_radius(blend.slider, CORNER_RADIUS, parts[index]);
    }
}

static void use_vir_clicked(lv_event_t* e)
{
    usb_modify_parameter(TONEX_PARAM_CABINET_TYPE, TONEX_CABINET_VIR);
    lv_dropdown_set_selected(objects.ui_cabinet_model_dropdown, TONEX_CABINET_VIR);
}

static void create_notice(lv_obj_t* field)
{
    notice = display_create_box(field, 96, 216, 360, 160);
    lv_obj_set_style_bg_opa(notice, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(notice, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);

    lv_obj_t* text = display_create_label(notice, "Mics only work with the VIR cabinet.", COLOR_TEXT);
    lv_obj_set_style_text_align(text, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(text, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(text, 8, LV_PART_MAIN);
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, 24);

    lv_obj_t* button = display_create_button(notice, "Switch to VIR", 360, 60, use_vir_clicked);
    lv_obj_align(button, LV_ALIGN_BOTTOM_MID, 0, 0);
    display_style_lit(button, true);
}

static void close_clicked(lv_event_t* e)
{
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

static void help_clicked(lv_event_t* e)
{
    display_help_open(HELP_MICS);
}

#ifdef HAS_WS349_UI
typedef struct {
    uint16_t param;
    const char* name;
    lv_obj_t *slider, *value;
} tMicFader;

static tMicFader faders[] = {
    {.param = TONEX_PARAM_VIR_BLEND, .name = "Blend"},
    {.param = TONEX_PARAM_VIR_MIC_1_X, .name = "X"}, {.param = TONEX_PARAM_VIR_MIC_1_Z, .name = "Z"},
    {.param = TONEX_PARAM_VIR_MIC_2_X, .name = "X"}, {.param = TONEX_PARAM_VIR_MIC_2_Z, .name = "Z"}
};

static void show_fader(tMicFader* f, int value)
{
    char text[24];
    if (f->param == TONEX_PARAM_VIR_BLEND)
        snprintf(text, sizeof(text), "%s %d", f->name, value);
    else
        snprintf(text, sizeof(text), "%s %d.%d", f->name, value / 10, value % 10);
    display_set_text(f->value, text);
}

static void fader_changed(lv_event_t* e)
{
    tMicFader* f = lv_event_get_user_data(e);
    int value = lv_slider_get_value(f->slider);
    show_fader(f, value);
    usb_modify_parameter(f->param, f->param == TONEX_PARAM_VIR_BLEND ? value : value / 10.0f);
}

static void add_fader(tMicFader* f, int x, int y, int width, uint32_t color)
{
    bool blend = f->param == TONEX_PARAM_VIR_BLEND;
    int offset = blend ? 116 : 80;
    f->value = ws349_text(overlay, "", x, y - 11, COLOR_TEXT);
    lv_obj_t* s = f->slider = lv_slider_create(overlay);
    lv_slider_set_range(s, blend ? -100 : 0, 100);
    if (blend) lv_slider_set_mode(s, LV_SLIDER_MODE_SYMMETRICAL);
    lv_obj_set_size(s, strip_x(width - offset - 16), strip_y(8));
    lv_obj_set_pos(s, strip_x(x + offset), strip_y(y - 4));
    lv_obj_set_ext_click_area(s, strip_y(16));
    lv_obj_set_style_bg_color(s, lv_color_hex(0x38454e), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s, lv_color_hex(color), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s, lv_color_hex(color), LV_PART_KNOB);
    lv_obj_set_style_pad_ver(s, strip_y(10), LV_PART_KNOB);
    lv_obj_set_style_pad_hor(s, strip_x(2), LV_PART_KNOB);
    lv_obj_add_event_cb(s, fader_changed, LV_EVENT_VALUE_CHANGED, f);
}

static void strip_mics(void)
{
    lv_obj_set_style_pad_all(overlay, 0, 0);
    ws349_text(overlay, "VIR Mics", 12, 16, COLOR_TEXT);
    add_fader(&faders[0], 114, 27, 346, COLOR_CREAM);
    ws349_guard_button(ws349_key(overlay, 476, 5, 54, 44, "?", help_clicked));
    ws349_guard_button(ws349_key(overlay, 536, 5, 98, 44, "Close", close_clicked));
    for (int i = 0; i < MIC_COUNT; ++i)
    {
        int y = 82 + 58*i;
        tMicControls* mic = &Controls[i];
        lv_obj_t* key = ws349_key(overlay, 6, y - 26, 184, 52, "", type_clicked);
        lv_obj_remove_event_cb(key, type_clicked);
        lv_obj_add_event_cb(key, type_clicked, LV_EVENT_CLICKED, mic);
        ws349_guard_button(key);
        mic->type_label = lv_obj_get_child(key, 0);
        lv_obj_set_style_text_color(mic->type_label, lv_color_hex(mic->color), 0);
        add_fader(&faders[1+2*i], 204, y, 202, mic->color);
        add_fader(&faders[2+2*i], 426, y, 200, mic->color);
    }
    notice = display_create_box(overlay, 0, strip_y(54), LV_HOR_RES, strip_y(118));
    lv_obj_set_style_bg_opa(notice, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(notice, lv_color_hex(COLOR_PANEL), 0);
    lv_obj_add_flag(notice, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t* hint = ws349_text(notice, "Mics only work with the VIR cabinet.", 0, 0, COLOR_TEXT);
    lv_obj_align(hint, LV_ALIGN_LEFT_MID, strip_x(20), 0);
    lv_obj_t* key = ws349_key(notice, 416, 26, 210, 66, "Switch to VIR", use_vir_clicked);
    lv_obj_set_style_bg_color(key, lv_color_hex(0x16613f), 0);
    ws349_guard_button(key);
}

static void refresh_strip_mics(void)
{
    float value;
    bool vir = display_param_get(TONEX_PARAM_CABINET_TYPE, &value) && (int)value == TONEX_CABINET_VIR;
    display_set_hidden(notice, vir);
    display_set_hidden(faders[0].slider, !vir);
    display_set_hidden(faders[0].value, !vir);
    if (!vir) return;
    for (int i = 0; i < MIC_COUNT; ++i)
    {
        if (display_param_get(Controls[i].type_param, &value) && value >= 0 && value < MIC_TYPE_COUNT)
        {
            char text[32];
            snprintf(text, sizeof(text), "Mic %d  %s", i+1, TypeNames[(int)value]);
            display_set_text(Controls[i].type_label, text);
        }
    }
    for (size_t i = 0; i < sizeof(faders)/sizeof(faders[0]); ++i)
    {
        tMicFader* f = &faders[i];
        if (lv_slider_is_dragged(f->slider) || !display_param_get(f->param, &value)) continue;
        int v = lroundf(value * (f->param == TONEX_PARAM_VIR_BLEND ? 1 : 10));
        lv_slider_set_value(f->slider, v, LV_ANIM_OFF);
        show_fader(f, v);
    }
}
#endif

static void create_overlay(void)
{
    overlay = display_create_overlay(objects.settings);
#ifdef HAS_WS349_UI
    if (ws349_active()) { strip_mics(); return; }
#endif
    display_create_header(overlay, "Cabinet Mics", close_clicked);
    display_create_help_button(overlay, HELP_BUTTON_RIGHT, help_clicked);

    lv_obj_t* field = display_mic_field_create(overlay, FIELD_LEFT, FIELD_TOP);
    for (uint8_t index = 0; index < MIC_COUNT; index++)
    {
        create_mic_controls(&Controls[index], index + 1, FIELD_TOP + index * MIC_GROUP_HEIGHT);
    }
    create_blend();
    create_notice(field);
}

static void show_mic(uint8_t index)
{
    float type;
    float x;
    float z;
    char text[24];

    if (display_param_get(Controls[index].type_param, &type) && (type >= 0) && (type < MIC_TYPE_COUNT))
    {
        display_set_text(Controls[index].type_label, TypeNames[(int32_t)type]);
    }

    display_mic_field_get_position(index, &x, &z);
    snprintf(text, sizeof(text), "X %.1f  Z %.1f", x, z);
    display_set_text(Controls[index].position_label, text);
}

bool display_cabinet_is_open(void)
{
    return overlay && !lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

void display_cabinet_refresh(void)
{
    float type;

    if (!display_cabinet_is_open())
    {
        return;
    }

#ifdef HAS_WS349_UI
    if (ws349_active()) { refresh_strip_mics(); return; }
#endif
    display_mic_field_refresh();
    for (uint8_t index = 0; index < MIC_COUNT; index++)
    {
        show_mic(index);
    }
    if (display_param_get(TONEX_PARAM_CABINET_TYPE, &type))
    {
        display_set_hidden(notice, (int32_t)type == TONEX_CABINET_VIR);
    }
}

void display_cabinet_open(void)
{
    if (overlay == NULL)
    {
        create_overlay();
    }
    display_set_hidden(overlay, false);
    lv_obj_move_foreground(overlay);
    display_cabinet_refresh();
}
