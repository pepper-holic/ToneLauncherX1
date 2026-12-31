#include "display_ws349.h"

#ifdef HAS_WS349_UI
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "screens.h"
#include "control.h"
#include "tonex_params.h"
#include "display_param.h"
#include "display_stage.h"
#include "display_cabinet.h"
#include "display_widgets.h"
#include "esp_heap_caps.h"
#include "ui_language.h"

// The generated tab view still owns the pedal controls. Only the visible
// set of up to four dials needs LVGL objects on the strip.
enum { GATE, COMP, AMP, EQ, MOD, DELAY, REVERB, GLOBAL, TAB_COUNT };
typedef struct {
    const char* name;
    lv_obj_t** source;
} Binding;
typedef struct {
    lv_obj_t* tile;
    lv_obj_t* caption;
    lv_obj_t* number;
    lv_obj_t* source;
    int ticks;
} Dial;

#define KNOB(text, id) {text, &objects.ui_##id##_slider}
static const Binding knobs[TAB_COUNT][4] = {
    [GATE] = {KNOB("Threshold dB", noise_gate_threshold), KNOB("Release ms", noise_gate_release), KNOB("Depth dB", noise_gate_depth)},
    [COMP] = {KNOB("Threshold dB", compressor_threshold), KNOB("Attack ms", compressor_attack), KNOB("Gain dB", compressor_gain)},
    [AMP] = {KNOB("Gain", amplifier_gain), KNOB("Volume", amplifier_volume), KNOB("Presence", amplifier_presense), KNOB("Depth", amplifier_depth)},
    [EQ] = {KNOB("Bass", eq_bass), KNOB("Mid", eq_mid), {"Mid Q", &objects.ui_eq_mid_qslider}, KNOB("Treble", eq_treble)},
    [MOD] = {KNOB(NULL, modulation_param1), KNOB(NULL, modulation_param2), KNOB(NULL, modulation_param3), KNOB(NULL, modulation_param4)},
    [DELAY] = {KNOB("Time ms", delay_ts), KNOB("Feedback %", delay_feedback), KNOB("Mix %", delay_mix)},
    [REVERB] = {KNOB("Mix %", reverb_mix), KNOB("Time", reverb_time), KNOB("Pre-Delay ms", reverb_predelay), KNOB("Color", reverb_color)},
    [GLOBAL] = {KNOB("BPM", bpm), KNOB("Input Trim dB", input_trim), KNOB("Tuning Hz", tuning_reference), KNOB("Volume dB", volume)}
};
static Dial dials[4];
static lv_obj_t* freq[3];
static lv_obj_t *back, *keys[5], *tools, *more_key;
static lv_obj_t *global_header, *global_keys[3];
static int tab = -1;
static bool frequency;
static int columns;
static Dial* active;
static bool dragging;
static uint32_t preset;
static int start_y, start_value;

static bool is_list(lv_obj_t* obj)
{
    return lv_obj_check_type(obj, &lv_dropdown_class);
}

// A single opaque, pre-scaled knob face is shared by all the controls.
static lv_img_dsc_t face;
static void make_face(void)
{
    int w = strip_x(68), h = strip_y(68);
    lv_color_t* pixels = heap_caps_malloc(w*h*sizeof(*pixels), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!pixels) return; // The scale and readout work on their own.
    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            int dx = (2*x+1-w)*100/w, dy = (2*y+1-h)*100/h;
            int rr = dx*dx + dy*dy;
            int shade = 44 - dy/6;
            if (rr > 9000) shade = dy < 0 ? 67 : 9;
            pixels[y*w+x] = rr > 10000 ? lv_color_hex(0x1d2327) : lv_color_make(shade-4, shade, shade+4);
        }
    }
    face.header.cf = LV_IMG_CF_TRUE_COLOR;
    face.header.w = w;
    face.header.h = h;
    face.data_size = w*h*sizeof(*pixels);
    face.data = (const uint8_t*)pixels;
}

// Use physical panel coordinates for the scale. An LVGL arc in framebuffer
// coordinates would become a flattened ellipse on the 640 x 172 LCD.
#define TICKS 54
static void draw_scale(lv_event_t* e)
{
    Dial* dial = lv_event_get_user_data(e);
    lv_draw_ctx_t* ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(dial->tile, &a);
    int x = (a.x1 + a.x2) / 2, y = a.y1 + strip_y(44);
    if (face.data)
    {
        lv_draw_img_dsc_t image;
        lv_draw_img_dsc_init(&image);
        int left = x - face.header.w/2, top = y - face.header.h/2;
        lv_area_t area = {left, top, left + face.header.w - 1, top + face.header.h - 1};
        lv_draw_img(ctx, &image, &area, &face);
    }
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.round_start = line.round_end = true;
    for (int i = 0; i <= TICKS; ++i)
    {
        int angle = 225 - 5*i;
        int dx = lv_trigo_sin(angle + 90), dy = -lv_trigo_sin(angle);
        int r = i == dial->ticks ? 32 : 37;
        lv_point_t p = {x + strip_x(r)*dx/32768, y + strip_y(r)*dy/32768};
        lv_point_t q = {x + strip_x(41)*dx/32768, y + strip_y(41)*dy/32768};
        line.width = i == dial->ticks ? 6 : 4;
        line.color = lv_color_hex(i == dial->ticks ? 0xffffff : i < dial->ticks ? 0x71efae : 0x47555c);
        lv_draw_line(ctx, &line, &p, &q);
    }
}

static void readout(Dial* d)
{
    lv_obj_t* s = d->source;
    bool list = is_list(s);
    int lo = list ? 0 : lv_slider_get_min_value(s);
    int hi = list ? lv_dropdown_get_option_cnt(s)-1 : lv_slider_get_max_value(s);
    int v = list ? lv_dropdown_get_selected(s) : lv_slider_get_value(s);
    int ticks = hi > lo ? (v-lo)*TICKS/(hi-lo) : 0;
    if (ticks != d->ticks)
    {
        d->ticks = ticks;
        lv_obj_invalidate(d->tile);
    }
    char text[24];
    if (list) lv_dropdown_get_selected_str(s, text, sizeof(text));
    else if (tab == AMP || (tab == EQ && !frequency)) snprintf(text, sizeof(text), "%.1f", v/10.0);
    else snprintf(text, sizeof(text), "%d", v);
    // Some pedal readings have more precision than their integer slider.
    if (!list && !active && (tab == MOD || tab == GLOBAL))
    {
        lv_obj_t* mod[] = {objects.ui_modulation_param1_value, objects.ui_modulation_param2_value,
            objects.ui_modulation_param3_value, objects.ui_modulation_param4_value};
        lv_obj_t* global[] = {objects.ui_bpm_value, objects.ui_input_trim_value,
            objects.ui_tuning_reference_value, objects.ui_volume_value};
        const char* reported = lv_label_get_text((tab == MOD ? mod : global)[d - dials]);
        size_t n = strspn(reported, "-0123456789.");
        if (n && n < sizeof(text) && strchr(reported, '.') && lroundf(strtof(reported, NULL)) == v)
            snprintf(text, sizeof(text), "%.*s", (int)n, reported);
    }
    const lv_font_t* font = strlen(text) > 3 ? &strip_small : &strip_large;
    if (lv_obj_get_style_text_font(d->number, 0) != font)
        lv_obj_set_style_text_font(d->number, font, 0);
    display_set_text(d->number, text);
}

bool ws349_turning(void)
{
    return active != NULL;
}

// The generated widgets can still have the previous model's visibility
// while the pedal is responding. Use the same switch as the header.
static lv_obj_t* synced_note(void)
{
    if (tab == DELAY && lv_obj_has_state(objects.ui_delay_sync_switch, LV_STATE_CHECKED))
        return objects.ui_delay_ts_dropdown;
    if (tab == MOD && lv_obj_has_state(objects.ui_modulation_sync_switch, LV_STATE_CHECKED))
        return objects.ui_modulation_ts_dropdown;
    return NULL;
}

static void turn(lv_event_t* e)
{
    Dial* d = lv_event_get_user_data(e);
    lv_obj_t* s = d->source;
    lv_event_code_t code = lv_event_get_code(e);
    bool list = is_list(s);
    if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST)
    {
        if (active == d && !list) lv_event_send(s, LV_EVENT_RELEASED, NULL);
        active = NULL;
        return;
    }
    lv_point_t p;
    lv_indev_get_point(lv_indev_get_act(), &p);
    int current = list ? lv_dropdown_get_selected(s) : lv_slider_get_value(s);
    if (code == LV_EVENT_PRESSED)
    {
        if (ws349_recent_header_release())
        {
            // Discard the whole stray contact even if it outlasts the guard.
            lv_indev_wait_release(lv_indev_get_act());
            return;
        }
        dragging = false;
        active = d;
        preset = control_get_current_preset_index();
        start_y = p.y;
        start_value = current;
        return;
    }
    if (active != d || preset != control_get_current_preset_index()) return;
    if (d == &dials[0] && (tab == DELAY || tab == MOD))
    {
        // Do not redirect a drag if sync changes under the finger.
        if (list != (synced_note() != NULL)) return;
    }
    else if (lv_obj_has_flag(s, LV_OBJ_FLAG_HIDDEN)) return;
    int delta = start_y - p.y;
    if (!dragging)
    {
        if (LV_ABS(delta) < strip_y(6)) return;
        dragging = true;
    }
    int min = list ? 0 : lv_slider_get_min_value(s);
    int max = list ? lv_dropdown_get_option_cnt(s)-1 : lv_slider_get_max_value(s);
    int value = start_value + lroundf((float)delta*(max-min)/strip_y(150));
    value = LV_CLAMP(min, value, max);
    if (current == value) return;
    if (list) lv_dropdown_set_selected(s, value);
    else lv_slider_set_value(s, value, LV_ANIM_OFF);
    lv_event_send(s, LV_EVENT_VALUE_CHANGED, NULL);
    readout(d);
}

static void update_dials(void)
{
    lv_obj_t* mod_labels[] = {objects.ui_modulation_param1_label, objects.ui_modulation_param2_label,
        objects.ui_modulation_param3_label, objects.ui_modulation_param4_label};
    static const char* const bands[] = {"Bass Hz", "Mid Hz", "Treble Hz"};
    lv_obj_t* note = synced_note();
    int count = frequency || !knobs[tab][3].source ||
        (tab == MOD && lv_obj_has_flag(objects.ui_modulation_param4_slider, LV_OBJ_FLAG_HIDDEN)) ? 3 : 4;
    for (int i = 0; i < count; ++i)
    {
        Dial* d = &dials[i];
        if (count != columns)
        {
            lv_obj_set_pos(d->tile, strip_x(6 + i*634/count), strip_y(56));
            lv_obj_set_size(d->tile, strip_x(634/count-6), strip_y(110));
        }
        const Binding* b = &knobs[tab][i];
        d->source = frequency ? freq[i] : *b->source;
        const char* name = frequency ? bands[i] : tab == MOD ? lv_label_get_text(mod_labels[i]) : b->name;
        if (i == 0 && note)
        {
            d->source = note;
            name = "Sync";
        }
        display_set_text(d->caption, name);
        readout(d);
    }
    display_set_hidden(dials[3].tile, count == 3);
    columns = count;
}

static void update_header(void);
static void key_clicked(lv_event_t* e)
{
    lv_obj_t* key = lv_event_get_target(e);
    lv_obj_t* control = lv_obj_get_user_data(key);
    if (control)
    {
        if (is_list(control))
        {
            lv_dropdown_set_selected(control, (lv_dropdown_get_selected(control)+1) % lv_dropdown_get_option_cnt(control));
            lv_event_send(control, LV_EVENT_VALUE_CHANGED, NULL);
        }
        else lv_event_send(control, LV_EVENT_RELEASED, NULL);
    }
    else if (tab == AMP) display_cabinet_open();
    else if (tab == EQ)
    {
        frequency = key == keys[1];
        if (frequency) display_param_refresh();
    }
    update_header();
    update_dials();
}

// Keep the function name fixed while the right-hand value follows the
// same switch used by the pedal, including changes received over USB.
static void create_global_header(void)
{
    lv_obj_t* controls[] = {objects.ui_cab_bypass_switch, objects.ui_direct_monitor_switch, objects.ui_tempo_source_switch};
    static const char* const names[] = {"Cab Bypass", "Monitor", "Tempo"};
    static const int x[] = {81, 231, 357, 503};
    global_header = display_create_box(objects.settings, 0, 0, strip_x(498), strip_y(50));
    lv_obj_t* title = display_create_label(global_header, "Global", COLOR_TEXT);
    lv_obj_set_style_text_font(title, &strip_small, 0);
    lv_obj_set_pos(title, strip_x(8), strip_y(28) - strip_small.line_height/2);
    for (int i = 0; i < 3; ++i)
    {
        bool tempo = i == 2;
        lv_obj_t* button = ws349_key(global_header, x[i], 6, x[i+1]-x[i]-5, 44, names[i], key_clicked);
        global_keys[i] = button;
        ws349_guard_button(button);
        lv_obj_set_user_data(button, controls[i]);
        if (tempo) lv_obj_set_style_bg_color(button, lv_color_hex(0x1d3549), 0);
        else lv_obj_set_style_bg_color(button, lv_color_hex(0x164331), LV_STATE_CHECKED);
        lv_obj_t* name = lv_obj_get_child(button, 0);
        lv_obj_set_style_text_font(name, &strip_compact, 0);
        lv_obj_align(name, LV_ALIGN_LEFT_MID, strip_x(7), 0);
        lv_obj_t* value = display_create_label(button, "", tempo ? 0x90ceff : 0xb8c5cd);
        lv_obj_set_style_text_font(value, &strip_compact, 0);
        lv_obj_align(value, LV_ALIGN_RIGHT_MID, -strip_x(7), 0);
    }
    lv_obj_add_flag(global_header, LV_OBJ_FLAG_HIDDEN);
}

static void update_global_header(void)
{
    for (int i = 0; i < 3; ++i)
    {
        lv_obj_t* button = global_keys[i];
        bool on = lv_obj_has_state(lv_obj_get_user_data(button), LV_STATE_CHECKED);
        lv_obj_t* value = lv_obj_get_child(button, 1);
        if (i == 2)
        {
            display_set_text(value, on ? "Preset" : "Global");
            continue;
        }
        if (on != lv_obj_has_state(button, LV_STATE_CHECKED))
        {
            if (on) lv_obj_add_state(button, LV_STATE_CHECKED);
            else lv_obj_clear_state(button, LV_STATE_CHECKED);
            lv_obj_set_style_text_color(value, lv_color_hex(on ? 0x77efb3 : 0xb8c5cd), 0);
        }
        display_set_text(value, on ? "ON" : "OFF");
    }
}

static int left, used;
static void key(lv_obj_t* control, const char* off, const char* on, int width)
{
    lv_obj_t* button = keys[used++];
    char text[32];
    bool lit = control && lv_obj_has_state(control, LV_STATE_CHECKED);
    if (control && is_list(control))
    {
        lv_dropdown_get_selected_str(control, text, sizeof(text));
        off = text;
    }
    if (!control && tab == EQ) lit = frequency == (used == 2);
    lv_obj_set_user_data(button, control);
    display_set_hidden(button, false);
    if (lv_obj_get_style_x(button, 0) != strip_x(left)) lv_obj_set_x(button, strip_x(left));
    if (lv_obj_get_style_width(button, 0) != strip_x(width)) lv_obj_set_width(button, strip_x(width));
    if (lit) lv_obj_add_state(button, LV_STATE_CHECKED);
    else lv_obj_clear_state(button, LV_STATE_CHECKED);
    display_set_text(lv_obj_get_child(button, 0), lit && on ? on : off);
    left += width + 5;
}

static void update_header(void)
{
    if (tab == GLOBAL)
    {
        update_global_header();
        return;
    }
    static const char* const titles[] = {"< Gate","< Comp","< Amp","< EQ","< Mod","< Delay","< Reverb"};
    display_set_text(lv_obj_get_child(back, 0), titles[tab]);
    left = 113;
    used = 0;
    lv_obj_t* enabled = display_stage_enable_switch((tStageId)tab);
    lv_obj_t* position[] = {objects.ui_noise_gate_post_switch, objects.ui_compressor_post_switch,
        NULL, objects.ui_eq_post_switch, objects.ui_modulation_post_switch, objects.ui_delay_post_switch,
        objects.ui_reverb_post_switch, NULL};
    if (enabled) key(enabled, "OFF", "ON", 57);
    switch (tab)
    {
        case AMP:
            key(objects.ui_cabinet_model_dropdown, "", NULL, 154);
            key(NULL, "Mics", NULL, 80);
            break;
        case EQ:
            key(NULL, ui_language_is_english() ? "Tone" : "음색", NULL, 88);
            key(NULL, ui_language_is_english() ? "Freq" : "주파수", NULL, 104);
            break;
        case MOD:
            key(objects.ui_modulation_model_dropdown, "", NULL, 122);
            key(objects.ui_modulation_sync_switch, "Sync", "Sync", 76);
            break;
        case DELAY:
            key(objects.ui_delay_model_dropdown, "", NULL, 85);
            key(objects.ui_delay_sync_switch, "Sync", "Sync", 66);
            key(objects.ui_delay_ping_pong_switch, "Pong", "Pong", 67);
            break;
        case REVERB:
            key(objects.ui_reverb_model_dropdown, "", NULL, 126);
            break;
    }
    if (position[tab]) key(position[tab], tab == REVERB ? "Post" : "Pre", tab == REVERB ? "Last" : "Post", 66);
    while (used < 5) display_set_hidden(keys[used++], true);
}

static void refresh(lv_timer_t* timer)
{
    if (lv_scr_act() != objects.settings) return;
    int next = lv_tabview_get_tab_act(objects.ui_settings_tab_view);
    if (next >= TAB_COUNT || active) return;
    if (next != tab)
    {
        frequency = false;
        tab = next;
        display_set_hidden(global_header, tab != GLOBAL);
        display_set_hidden(back, tab == GLOBAL);
        display_set_hidden(more_key, false);
        if (tab == GLOBAL)
            for (int i = 0; i < 5; ++i) display_set_hidden(keys[i], true);
        int width = tab == GLOBAL ? 52 : tab == DELAY ? 50 : 86;
        lv_obj_set_x(more_key, strip_x(555 - width));
        lv_obj_set_width(more_key, strip_x(width));
        display_set_hidden(tools, true);
        lv_obj_clear_state(more_key, LV_STATE_CHECKED);
    }
    // Most tabs use only the generated sliders. Avoid taking the pedal
    // parameter mutex for hidden EQ frequencies every 100 ms.
    if (display_cabinet_is_open())
    {
        display_cabinet_refresh();
        return;
    }
    if (frequency) display_param_refresh();
    update_header();
    update_dials();
}

static void loaded(lv_event_t* e)
{
    tab = -1;
    refresh(NULL);
    lv_obj_update_layout(objects.settings);
}

static void more(lv_event_t* e)
{
    bool opening = lv_obj_has_flag(tools, LV_OBJ_FLAG_HIDDEN);
    display_set_hidden(tools, !opening);
    if (tab == GLOBAL)
    {
        display_set_hidden(global_header, opening);
        display_set_hidden(more_key, opening);
        display_set_hidden(back, !opening);
        display_set_text(lv_obj_get_child(back, 0), "< Global");
    }
    else if (opening) lv_obj_add_state(more_key, LV_STATE_CHECKED);
    else lv_obj_clear_state(more_key, LV_STATE_CHECKED);
}

static void leave(lv_event_t* e)
{
    bool go_back = lv_event_get_target(e) == back;
    if (go_back && tab == GLOBAL)
    {
        more(e);
        return;
    }
    ws349_return_from_settings(go_back);
    lv_event_send(objects.ui_closeimage, LV_EVENT_PRESSED, NULL);
}

void ws349_knobs_init(lv_obj_t* menu)
{
    make_face();
    tools = menu;
    lv_obj_add_flag(objects.ui_settings_tab_view, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(objects.ui_closeimage, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(objects.settings, lv_color_hex(0x0d1012), 0);
    const uint16_t bands[] = {TONEX_PARAM_EQ_BASS_FREQ, TONEX_PARAM_EQ_MID_FREQ, TONEX_PARAM_EQ_TREBLE_FREQ};
    for (int i = 0; i < 3; ++i)
    {
        tParamSlider parts = display_param_create(objects.ui_eq_tab, bands[i], "");
        freq[i] = parts.slider;
    }
    create_global_header();
    back = ws349_key(objects.settings, 6, 6, 102, 44, "", leave);
    ws349_guard_button(back);
    for (int i = 0; i < 5; ++i)
    {
        keys[i] = ws349_key(objects.settings, 0, 6, 60, 44, "", key_clicked);
        ws349_guard_button(keys[i]);
        lv_obj_set_style_bg_color(keys[i], lv_color_hex(0x196947), LV_STATE_CHECKED);
    }
    more_key = ws349_key(objects.settings, 505, 6, 50, 44, "...", more);
    ws349_guard_button(more_key);
    lv_obj_set_style_bg_color(more_key, lv_color_hex(0x196947), LV_STATE_CHECKED);
    ws349_guard_button(ws349_key(objects.settings, 560, 6, 74, 44, "Close", leave));
    for (int i = 0; i < 4; ++i)
    {
        Dial* d = &dials[i];
        d->tile = display_create_box(objects.settings, 0, 0, 1, 1);
        lv_obj_set_style_bg_color(d->tile, lv_color_hex(0x1d2327), 0);
        lv_obj_set_style_bg_opa(d->tile, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(d->tile, 10, 0);
        lv_obj_add_flag(d->tile, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK);
        lv_obj_clear_flag(d->tile, LV_OBJ_FLAG_GESTURE_BUBBLE);
        lv_obj_add_event_cb(d->tile, draw_scale, LV_EVENT_DRAW_MAIN, d);
        lv_obj_add_event_cb(d->tile, turn, LV_EVENT_PRESSED, d);
        lv_obj_add_event_cb(d->tile, turn, LV_EVENT_PRESSING, d);
        lv_obj_add_event_cb(d->tile, turn, LV_EVENT_RELEASED, d);
        lv_obj_add_event_cb(d->tile, turn, LV_EVENT_PRESS_LOST, d);
        d->caption = display_create_label(d->tile, "", COLOR_TEXT);
        lv_obj_set_style_text_font(d->caption, &strip_small, 0);
        lv_obj_align(d->caption, LV_ALIGN_BOTTOM_MID, 0, -strip_y(3));
        d->number = display_create_label(d->tile, "", COLOR_TEXT);
        lv_obj_align(d->number, LV_ALIGN_CENTER, 0, -strip_y(11));
    }
    lv_obj_move_foreground(menu);
    lv_obj_add_event_cb(objects.settings, loaded, LV_EVENT_SCREEN_LOADED, NULL);
    lv_timer_create(refresh, 100, NULL);
}
#endif
