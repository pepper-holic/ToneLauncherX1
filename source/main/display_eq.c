#include "sdkconfig.h"


#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "tonex_params.h"
#include "usb_comms.h"
#include "display_eq.h"
#include "display_eq_graph.h"
#include "display_front.h"
#include "display_help.h"
#include "display_param.h"
#include "display_slider.h"
#include "display_value_box.h"
#include "display_widgets.h"

#define SEND_INTERVAL           50          // msec
#define SETTLE_TIME             400         // msec, until the pedal has the last position
#define KNOB_MAX                10.0f
#define TENTHS                  10
#define WHOLE                   1
#define BOX_COUNT               (EQ_BAND_COUNT + 1)
#define Q_BOX                   EQ_BAND_COUNT

typedef struct
{
    const char* name;
    const char* zoom_title;
    uint16_t knob_param;
    uint16_t freq_param;
    float min_freq;
    float max_freq;
    lv_obj_t** knob_slider;
    lv_obj_t** knob_label;
} tBand;

// ranges as in tonex_params.c
static const tBand Bands[EQ_BAND_COUNT] =
{
    [EQ_BASS] = {"Bass", "Bass Freq", TONEX_PARAM_EQ_BASS, TONEX_PARAM_EQ_BASS_FREQ, 75, 600,
        &objects.ui_eq_bass_slider, &objects.ui_eq_bass_value},
    [EQ_MID] = {"Mid", "Mid Freq", TONEX_PARAM_EQ_MID, TONEX_PARAM_EQ_MID_FREQ, 150, 5000,
        &objects.ui_eq_mid_slider, &objects.ui_eq_mid_value},
    [EQ_TREBLE] = {"Treble", "Treble Freq", TONEX_PARAM_EQ_TREBLE, TONEX_PARAM_EQ_TREBLE_FREQ, 1000, 4000,
        &objects.ui_eq_treble_slider, &objects.ui_eq_treble_value},
};

static const lv_area_t SmallArea = {48, 240, 591, 317};
static const lv_area_t LargeArea = {SCREEN_MARGIN, 72, 800 - SCREEN_MARGIN - 1, 387};

static tEqGraph small_graph;
static tEqGraph large_graph;
static lv_obj_t* overlay = NULL;
static tValueBox Boxes[BOX_COUNT];
static tEqSettings settings;

static bool is_dragging = false;
static bool has_moved = false;
static tEqBand dragged_band;
static lv_point_t start_finger;
static lv_point_t start_dot;
static float start_knob;
static float start_frequency;
static uint32_t dragged_preset;
static uint32_t last_send_time;
static uint32_t last_move_time;

static float* get_knob(tEqBand band)
{
    float* const knobs[EQ_BAND_COUNT] = {&settings.bass, &settings.mid, &settings.treble};
    return knobs[band];
}

static float* get_frequency(tEqBand band)
{
    float* const frequencies[EQ_BAND_COUNT] = {&settings.bass_freq, &settings.mid_freq, &settings.treble_freq};
    return frequencies[band];
}

static bool is_open(void)
{
    return (overlay != NULL) && !lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

static void show_settings(void)
{
    char text[24];

    display_eq_graph_show(&small_graph, &settings);
    if (!is_open())
    {
        return;
    }

    display_eq_graph_show(&large_graph, &settings);
    for (uint32_t band = 0; band < EQ_BAND_COUNT; band++)
    {
        snprintf(text, sizeof(text), "%.1f   %.0f Hz", *get_knob(band), *get_frequency(band));
        display_set_text(Boxes[band].value, text);
    }
    snprintf(text, sizeof(text), "%.1f", settings.mid_q);
    display_set_text(Boxes[Q_BOX].value, text);
}

static void send_band(void)
{
    if (control_get_current_preset_index() == dragged_preset)
    {
        usb_modify_parameter(Bands[dragged_band].knob_param, *get_knob(dragged_band));
        usb_modify_parameter(Bands[dragged_band].freq_param, *get_frequency(dragged_band));
        last_send_time = lv_tick_get();
    }
}

static lv_point_t get_finger(void)
{
    lv_point_t point;

    lv_indev_get_point(lv_indev_get_act(), &point);
    point.x -= large_graph.obj->coords.x1;
    point.y -= large_graph.obj->coords.y1;
    return point;
}

static void grab_nearest_band(void)
{
    lv_point_t finger = get_finger();
    int32_t nearest = INT32_MAX;

    for (uint32_t band = 0; band < EQ_BAND_COUNT; band++)
    {
        int32_t x = finger.x - large_graph.dots[band].x;
        int32_t y = finger.y - large_graph.dots[band].y;

        if (x * x + y * y < nearest)
        {
            nearest = x * x + y * y;
            dragged_band = band;
        }
    }
    start_finger = finger;
    start_dot = large_graph.dots[dragged_band];
    start_knob = *get_knob(dragged_band);
    start_frequency = *get_frequency(dragged_band);
    dragged_preset = control_get_current_preset_index();
    is_dragging = true;
    has_moved = false;
}

// at once, the report of the pedal comes later
static void show_on_knob(void)
{
    char text[8];

    snprintf(text, sizeof(text), "%.1f", *get_knob(dragged_band));
    lv_slider_set_value(*Bands[dragged_band].knob_slider, lroundf(*get_knob(dragged_band) * TENTHS), LV_ANIM_OFF);
    display_set_text(*Bands[dragged_band].knob_label, text);
}

static void move_band(void)
{
    const tBand* band = &Bands[dragged_band];
    lv_point_t finger = get_finger();
    lv_point_t distance = {finger.x - start_finger.x, finger.y - start_finger.y};

    if (!has_moved && (distance.x == 0) && (distance.y == 0))
    {
        return;
    }

    // steps of the shown numbers, so that the pedal gets what is on the screen
    float knob = roundf((start_knob + display_eq_graph_get_knob_change(&large_graph, dragged_band, distance.y)) * TENTHS) / TENTHS;
    float frequency = (distance.x == 0) ? start_frequency
        : roundf(display_eq_graph_get_frequency(&large_graph, start_dot.x + distance.x));

    *get_knob(dragged_band) = LV_CLAMP(0.0f, knob, KNOB_MAX);
    *get_frequency(dragged_band) = LV_CLAMP(band->min_freq, frequency, band->max_freq);
    show_on_knob();
    has_moved = true;
    last_move_time = lv_tick_get();
    show_settings();
    if (lv_tick_elaps(last_send_time) >= SEND_INTERVAL)
    {
        send_band();
    }
}

static void graph_event(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED)
    {
        grab_nearest_band();
    }
    else if ((code == LV_EVENT_PRESSING) && is_dragging)
    {
        if (control_get_current_preset_index() != dragged_preset)
        {
            is_dragging = false;
            return;
        }
        move_band();
    }
    else if (((code == LV_EVENT_RELEASED) || (code == LV_EVENT_PRESS_LOST)) && is_dragging)
    {
        is_dragging = false;
        if (has_moved)
        {
            send_band();
        }
    }
}

static void close_clicked(lv_event_t* e)
{
    display_set_hidden(overlay, true);
}

static void help_clicked(lv_event_t* e)
{
    display_help_open(HELP_EQ_GRAPH);
}

static void open_clicked(lv_event_t* e)
{
    if (overlay == NULL)
    {
        overlay = display_graph_overlay_create("EQ", close_clicked, help_clicked);
        display_eq_graph_create(&large_graph, overlay, &LargeArea, true);
        lv_obj_add_event_cb(large_graph.obj, graph_event, LV_EVENT_ALL, NULL);
        for (uint32_t index = 0; index < BOX_COUNT; index++)
        {
            display_value_box_create(&Boxes[index], overlay, index, BOX_COUNT);
        }
    }
    display_set_hidden(overlay, false);
    lv_obj_move_foreground(overlay);
    show_settings();
}

void display_eq_create(void)
{
    display_eq_graph_create(&small_graph, display_front_get_tab(), &SmallArea, false);
    lv_obj_add_event_cb(small_graph.obj, open_clicked, LV_EVENT_CLICKED, NULL);

    display_graph_add_hint(small_graph.obj);

    for (uint32_t band = 0; band < EQ_BAND_COUNT; band++)
    {
        // out of sight, the large knob works with them
        tParamSlider freq = display_param_create(objects.settings, Bands[band].freq_param, " Hz");
        display_front_hide(freq.slider);
        lv_obj_add_flag(freq.label, LV_OBJ_FLAG_HIDDEN);
        Boxes[band] = (tValueBox){.name = Bands[band].name, .zoom_title = Bands[band].zoom_title, .color = display_eq_graph_get_color(band),
            .slider = freq.slider, .slider_label = freq.label, .divider = WHOLE, .finish = FINISH_EQ};
    }
    Boxes[Q_BOX] = (tValueBox){.name = "Mid Q", .zoom_title = "Mid Q", .color = display_eq_graph_get_color(EQ_MID),
        .slider = objects.ui_eq_mid_qslider, .slider_label = objects.ui_eq_mid_qvalue, .divider = TENTHS, .finish = FINISH_EQ};
}

void display_eq_refresh(void)
{
    // the finger is ahead of the pedal
    if (has_moved && (control_get_current_preset_index() == dragged_preset)
        && (is_dragging || (lv_tick_elaps(last_move_time) < SETTLE_TIME)))
    {
        return;
    }

    for (uint32_t band = 0; band < EQ_BAND_COUNT; band++)
    {
        // the knobs are ahead of the pedal as well
        if (display_slider_is_turning())
        {
            *get_knob(band) = (float)lv_slider_get_value(*Bands[band].knob_slider) / TENTHS;
            *get_frequency(band) = lv_slider_get_value(Boxes[band].slider);
        }
        else
        {
            display_param_get(Bands[band].knob_param, get_knob(band));
            display_param_get(Bands[band].freq_param, get_frequency(band));
        }
    }
    if (display_slider_is_turning())
    {
        settings.mid_q = (float)lv_slider_get_value(Boxes[Q_BOX].slider) / TENTHS;
    }
    else
    {
        display_param_get(TONEX_PARAM_EQ_MIDQ, &settings.mid_q);
    }
    show_settings();
}

bool display_eq_is_dragging(void)
{
    return is_dragging && is_open();
}
