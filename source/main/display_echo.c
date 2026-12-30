/*
 Graphs of the delay and the reverb. They show and change the sliders of the knobs
*/

#include "sdkconfig.h"


#include <math.h>
#include "esp_err.h"
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "display_echo.h"
#include "display_echo_graph.h"
#include "display_front.h"
#include "display_graph_tag.h"
#include "display_help.h"
#include "display_value_box.h"
#include "display_widgets.h"
#include "note_time.h"

#define MAX_BOXES               4
#define NO_BOX                  (-1)
#define SMALL_TOP               244         // in line with the plates
#define SMALL_HEIGHT            50
#define MIN_DRAG_MIX            10          // percent, or the feedback would jump
// only the knob from 0 to 10 is known, not how long that is
#define GUESSED_TAIL            100         // msec
#define GUESSED_TAIL_STEP       140
#define TIME_DRAG_THRESHOLD     12          // logical pixels, about 7 on the 3.5-inch panel

enum { TIME, FEEDBACK, MIX, DELAY_BOXES };
enum { PRE_DELAY, REVERB_MIX, REVERB_TIME, COLOR, REVERB_BOXES };

typedef struct
{
    const char* name;
    const char* unit;
    uint32_t color;
    lv_obj_t** slider;
    lv_obj_t** label;
} tBoxConfig;

typedef struct
{
    const char* title;
    const char* note;
    tHelpId help;
    tFinish finish;
    uint32_t box_count;
    tBoxConfig boxes[MAX_BOXES];
    int8_t x_boxes[ECHO_DOT_COUNT];         // what the points change, green first
    int8_t y_boxes[ECHO_DOT_COUNT];
} tConfig;

typedef struct
{
    tEchoGraph small;
    tEchoGraph large;
    lv_obj_t* overlay;
    tGraphTags tags;
    tValueBox boxes[MAX_BOXES];
} tPage;

typedef struct
{
    bool is_active;
    bool has_moved[2];                      // sideways, up and down
    uint32_t dot;
    uint32_t preset;
    lv_point_t start;
    int32_t start_values[2];
    int32_t values[2];
    float steps[2];                         // value of a pixel
    int8_t boxes[2];
} tDrag;

static const tConfig Configs[ECHO_COUNT] =
{
    [ECHO_DELAY] =
    {
        "Delay", "The heights are an estimate", HELP_DELAY_GRAPH, FINISH_DELAY, DELAY_BOXES,
        {
            [TIME] = {"Time", " ms", COLOR_ACCENT, &objects.ui_delay_ts_slider, &objects.ui_delay_ts_value},
            [FEEDBACK] = {"Feedback", "%", COLOR_SECOND, &objects.ui_delay_feedback_slider, &objects.ui_delay_feedback_value},
            [MIX] = {"Mix", "%", COLOR_ACCENT, &objects.ui_delay_mix_slider, &objects.ui_delay_mix_value},
        },
        {TIME, NO_BOX}, {MIX, FEEDBACK}
    },
    [ECHO_REVERB] =
    {
        "Reverb", "The length and shape are an estimate", HELP_REVERB_GRAPH, FINISH_REVERB, REVERB_BOXES,
        {
            [PRE_DELAY] = {"Pre-Delay", " ms", COLOR_ACCENT, &objects.ui_reverb_predelay_slider, &objects.ui_reverb_predelay_value},
            [REVERB_MIX] = {"Mix", "%", COLOR_ACCENT, &objects.ui_reverb_mix_slider, &objects.ui_reverb_mix_value},
            [REVERB_TIME] = {"Time", "", COLOR_SECOND, &objects.ui_reverb_time_slider, &objects.ui_reverb_time_value},
            [COLOR] = {"Color", "", COLOR_SOFT, &objects.ui_reverb_color_slider, &objects.ui_reverb_color_value},
        },
        {PRE_DELAY, REVERB_TIME}, {REVERB_MIX, NO_BOX}
    },
};

static const lv_area_t LargeArea = {SCREEN_MARGIN, 72, 800 - SCREEN_MARGIN - 1, 387};

static tPage Pages[ECHO_COUNT];
static tDrag drag;

static const tConfig* get_config(const tPage* page)
{
    return &Configs[page - Pages];
}

static int32_t get_value(const tPage* page, uint32_t box)
{
    return lv_slider_get_value(*get_config(page)->boxes[box].slider);
}

static bool is_open(const tPage* page)
{
    return (page->overlay != NULL) && !lv_obj_has_flag(page->overlay, LV_OBJ_FLAG_HIDDEN);
}

static bool is_synced(const tPage* page)
{
    return (page == &Pages[ECHO_DELAY]) && lv_obj_has_state(objects.ui_delay_sync_switch, LV_STATE_CHECKED);
}

static tEchoShape get_shape(const tPage* page)
{
    if (page == &Pages[ECHO_REVERB])
    {
        return (tEchoShape){.is_reverb = true, .start = get_value(page, PRE_DELAY), .mix = get_value(page, REVERB_MIX),
            .tail = GUESSED_TAIL + get_value(page, REVERB_TIME) * GUESSED_TAIL_STEP};
    }

    int32_t time = is_synced(page)
        ? (int32_t)note_time_get_ms(lv_dropdown_get_selected(objects.ui_delay_ts_dropdown), LV_MAX(lv_slider_get_value(objects.ui_bpm_slider), 0))
        : get_value(page, TIME);
    return (tEchoShape){.start = time, .mix = get_value(page, MIX), .feedback = get_value(page, FEEDBACK),
        .is_ping_pong = lv_obj_has_state(objects.ui_delay_ping_pong_switch, LV_STATE_CHECKED)};
}

static void show_boxes(tPage* page, const tEchoShape* shape)
{
    const tConfig* config = get_config(page);
    char text[32];

    for (uint32_t box = 0; box < config->box_count; box++)
    {
        lv_snprintf(text, sizeof(text), "%d%s", (int)get_value(page, box), config->boxes[box].unit);
        display_set_text(page->boxes[box].value, text);
    }

    if (page == &Pages[ECHO_DELAY])
    {
        lv_obj_t* time = lv_obj_get_parent(page->boxes[TIME].value);
        if (is_synced(page))
        {
            char note[12];
            lv_dropdown_get_selected_str(objects.ui_delay_ts_dropdown, note, sizeof(note));
            lv_snprintf(text, sizeof(text), "%s   %d ms", note, (int)shape->start);
            display_set_text(page->boxes[TIME].value, text);
            // the note is selected with the knobs
            lv_obj_clear_flag(time, LV_OBJ_FLAG_CLICKABLE);
        }
        else
        {
            lv_obj_add_flag(time, LV_OBJ_FLAG_CLICKABLE);
        }
    }
}

// both values of a point, or the name and the only one
static void show_tags(tPage* page, const tEchoShape* shape)
{
    static const uint32_t Colors[ECHO_DOT_COUNT] = {COLOR_ACCENT, COLOR_SECOND};
    const tConfig* config = get_config(page);
    char texts[ECHO_DOT_COUNT][GRAPH_TAG_LENGTH];

    for (uint32_t dot = 0; dot < ECHO_DOT_COUNT; dot++)
    {
        int8_t x_box = config->x_boxes[dot];
        int8_t y_box = config->y_boxes[dot];

        if ((x_box != NO_BOX) && (y_box != NO_BOX))
        {
            lv_snprintf(texts[dot], GRAPH_TAG_LENGTH, "%d%s  %d%s", (int)shape->start, config->boxes[x_box].unit,
                (int)get_value(page, y_box), config->boxes[y_box].unit);
        }
        else
        {
            const tBoxConfig* box = &config->boxes[(x_box != NO_BOX) ? x_box : y_box];
            lv_snprintf(texts[dot], GRAPH_TAG_LENGTH, "%s %d%s", box->name, (int)lv_slider_get_value(*box->slider), box->unit);
        }
    }
    display_graph_tags_show(&page->tags, page->large.obj, ECHO_DOT_COUNT, page->large.dots, Colors, texts);
}

static void show_page(tPage* page)
{
    tEchoShape shape = get_shape(page);

    display_echo_graph_show(&page->small, &shape);
    if (is_open(page))
    {
        display_echo_graph_show(&page->large, &shape);
        show_tags(page, &shape);
        show_boxes(page, &shape);
    }
}

static lv_point_t get_finger(void)
{
    lv_point_t point;

    lv_indev_get_point(lv_indev_get_act(), &point);
    return point;
}

static float get_step(const tPage* page, int8_t box)
{
    const tEchoGraph* graph = &page->large;

    if (page == &Pages[ECHO_REVERB])
    {
        return (box == REVERB_MIX) ? -display_echo_graph_get_level_step(graph)
            : display_echo_graph_get_time_step(graph) / ((box == REVERB_TIME) ? GUESSED_TAIL_STEP : 1);
    }
    if (box == TIME)
    {
        return display_echo_graph_get_time_step(graph);
    }

    float step = -display_echo_graph_get_level_step(graph);
    if (box == FEEDBACK)
    {
        // a part of the first echo, and it may point down
        step = step * 100 / LV_MAX(graph->shape.mix, MIN_DRAG_MIX) * (graph->shape.is_ping_pong ? -1 : 1);
    }
    return step;
}

static void start_drag(const tPage* page)
{
    const tConfig* config = get_config(page);
    int32_t nearest = INT32_MAX;

    drag = (tDrag){.is_active = true, .start = get_finger(), .preset = control_get_current_preset_index()};
    for (uint32_t dot = 0; dot < ECHO_DOT_COUNT; dot++)
    {
        int32_t x = drag.start.x - page->large.obj->coords.x1 - page->large.dots[dot].x;
        int32_t y = drag.start.y - page->large.obj->coords.y1 - page->large.dots[dot].y;

        if (x * x + y * y < nearest)
        {
            nearest = x * x + y * y;
            drag.dot = dot;
        }
    }

    drag.boxes[0] = is_synced(page) ? NO_BOX : config->x_boxes[drag.dot];
    drag.boxes[1] = config->y_boxes[drag.dot];
    for (uint32_t axis = 0; axis < 2; axis++)
    {
        if (drag.boxes[axis] != NO_BOX)
        {
            drag.start_values[axis] = get_value(page, drag.boxes[axis]);
            drag.values[axis] = drag.start_values[axis];
            drag.steps[axis] = get_step(page, drag.boxes[axis]);
        }
    }
}

// The slider sends the value to the pedal, the same as with the knob
static void set_slider(const tPage* page, uint32_t axis)
{
    lv_obj_t* slider = *get_config(page)->boxes[drag.boxes[axis]].slider;

    lv_slider_set_value(slider, drag.values[axis], LV_ANIM_OFF);
    lv_event_send(slider, LV_EVENT_VALUE_CHANGED, NULL);
}

static void move_dot(tPage* page)
{
    lv_point_t finger = get_finger();
    int32_t distances[2] = {finger.x - drag.start.x, finger.y - drag.start.y};

    for (uint32_t axis = 0; axis < 2; axis++)
    {
        if (drag.boxes[axis] == NO_BOX)
        {
            continue;
        }

        const lv_obj_t* slider = *get_config(page)->boxes[drag.boxes[axis]].slider;
        int32_t delta = lroundf(distances[axis] * drag.steps[axis]);
        // Time has only eleven positions. Respond to a deliberate short drag
        // without changing the scale for longer movements or for Delay.
        if (page == &Pages[ECHO_REVERB] && drag.boxes[axis] == REVERB_TIME && delta == 0)
        {
            if (distances[axis] >= TIME_DRAG_THRESHOLD)
                delta = 1;
            else if (distances[axis] <= -TIME_DRAG_THRESHOLD)
                delta = -1;
        }
        int32_t value = drag.start_values[axis] + delta;
        value = LV_CLAMP(lv_slider_get_min_value(slider), value, lv_slider_get_max_value(slider));
        if (value != drag.values[axis])
        {
            drag.values[axis] = value;
            drag.has_moved[axis] = true;
            set_slider(page, axis);
        }
    }
    show_page(page);
}

// While moving, only the last slider is sure to be sent. So both are sent at the end
static void finish_drag(const tPage* page)
{
    drag.is_active = false;
    for (uint32_t axis = 0; axis < 2; axis++)
    {
        if (drag.has_moved[axis])
        {
            set_slider(page, axis);
            lv_event_send(*get_config(page)->boxes[drag.boxes[axis]].slider, LV_EVENT_RELEASED, NULL);
        }
    }
}

static void graph_event(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    tPage* page = lv_event_get_user_data(e);

    if (code == LV_EVENT_PRESSED)
    {
        start_drag(page);
    }
    else if (drag.is_active && (control_get_current_preset_index() != drag.preset))
    {
        drag.is_active = false;
    }
    else if (drag.is_active && (code == LV_EVENT_PRESSING))
    {
        move_dot(page);
    }
    else if (drag.is_active && ((code == LV_EVENT_RELEASED) || (code == LV_EVENT_PRESS_LOST)))
    {
        finish_drag(page);
    }
}

static void close_clicked(lv_event_t* e)
{
    display_set_hidden(lv_obj_get_parent(lv_event_get_target(e)), true);
}

static void help_clicked(lv_event_t* e)
{
    display_help_open(is_open(&Pages[ECHO_DELAY]) ? HELP_DELAY_GRAPH : HELP_REVERB_GRAPH);
}

static void open_clicked(lv_event_t* e)
{
    tPage* page = lv_event_get_user_data(e);
    const tConfig* config = get_config(page);

    if (page->overlay == NULL)
    {
        page->overlay = display_graph_overlay_create(config->title, close_clicked, help_clicked);
        display_echo_graph_create(&page->large, page->overlay, &LargeArea, true);
        lv_obj_add_event_cb(page->large.obj, graph_event, LV_EVENT_ALL, page);
        display_graph_add_note(page->large.obj, config->note);
        for (uint32_t index = 0; index < config->box_count; index++)
        {
            const tBoxConfig* box = &config->boxes[index];
            page->boxes[index] = (tValueBox){.name = box->name, .zoom_title = box->name, .color = box->color,
                .slider = *box->slider, .slider_label = *box->label, .divider = 1, .finish = config->finish};
            display_value_box_create(&page->boxes[index], page->overlay, index, config->box_count);
        }
    }
    display_set_hidden(page->overlay, false);
    lv_obj_move_foreground(page->overlay);
    show_page(page);
}

void display_echo_create(tEcho id, lv_coord_t x, lv_coord_t width)
{
    tPage* page = &Pages[id];
    lv_area_t area = {x, SMALL_TOP, x + width - 1, SMALL_TOP + SMALL_HEIGHT - 1};

    display_echo_graph_create(&page->small, display_front_get_tab(), &area, false);
    lv_obj_add_event_cb(page->small.obj, open_clicked, LV_EVENT_CLICKED, page);
    display_graph_add_hint(page->small.obj);
}

void display_echo_refresh(void)
{
    for (uint32_t id = 0; id < ECHO_COUNT; id++)
    {
        show_page(&Pages[id]);
    }
}

bool display_reverb_is_dragging(void)
{
    return drag.is_active && is_open(&Pages[ECHO_REVERB]);
}
