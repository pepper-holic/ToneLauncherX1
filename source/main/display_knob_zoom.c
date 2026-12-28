#include "sdkconfig.h"


#include <math.h>
#include <stdio.h>
#include <string.h>
#include "lvgl.h"
#include "screens.h"
#include "control.h"
#include "display_dial.h"
#include "display_knob_tap.h"
#include "display_knob_zoom.h"
#include "display_tool.h"
#include "display_widgets.h"

#define ZOOM_SIZE               457
#define OPEN_TIME_MS            150
#define CLOSE_TIME_MS           100
#define HOLD_TIME_MS            120         // a swipe over a knob has moved sideways by then, and a quick tap is over
#define POLL_TIME_MS            10
#define ANIMATION_END           1024
#define FULL_RANGE_PIXELS       300         // finger travel from minimum to maximum
#define CLOSE_WIDTH             110
#define DRAG_START_PIXELS       8           // ignores the trembling of a resting finger

static lv_obj_t* overlay = NULL;
static lv_obj_t* zoom_dial;
static lv_timer_t* finger_timer = NULL;
static lv_indev_t* finger;
static lv_obj_t* linked_slider;
static lv_obj_t* linked_label;
static char confirmed_text[16];             // of the label, when it was last looked at
static char unit[8];
static bool is_changed;
static tDial zoom_state;
static lv_area_t move_from;
static lv_area_t move_to;
static lv_area_t small_area;
static uint32_t opened_preset;
static float exact_value;
static lv_point_t press_point;
static uint32_t press_time;
static bool can_open;                       // not after a swipe has started
static lv_coord_t last_y;
static bool is_dragging;                    // the finger has moved far enough
static bool is_closing;
static bool stays_open;                     // until "Close", each touch turns it from where it is

static void show_confirmed_text(void)
{
    lv_snprintf(confirmed_text, sizeof(confirmed_text), "%s", lv_label_get_text(linked_label));
    memcpy(zoom_state.text, confirmed_text, sizeof(zoom_state.text));
}

// while turning, before the pedal has confirmed the value
static void show_turned_text(int32_t value)
{
    snprintf(zoom_state.text, sizeof(zoom_state.text), "%.*f%s", (zoom_state.divider > 1) ? 1 : 0, (float)value / zoom_state.divider, unit);
}

static void get_zoom_area(lv_area_t* area)
{
    area->x1 = (LV_HOR_RES - ZOOM_SIZE) / 2;
    area->y1 = (LV_VER_RES - ZOOM_SIZE) / 2;
    area->x2 = area->x1 + ZOOM_SIZE - 1;
    area->y2 = area->y1 + ZOOM_SIZE - 1;
}

static void move_step(void* dial, int32_t progress)
{
    int32_t size_from = lv_area_get_width(&move_from);
    int32_t size_to = lv_area_get_width(&move_to);

    lv_obj_set_pos(dial, move_from.x1 + (move_to.x1 - move_from.x1) * progress / ANIMATION_END,
        move_from.y1 + (move_to.y1 - move_from.y1) * progress / ANIMATION_END);
    int32_t size = size_from + (size_to - size_from) * progress / ANIMATION_END;
    lv_obj_set_size(dial, size, size);
}

static void start_move(const lv_area_t* target, uint32_t time, lv_anim_path_cb_t path, lv_anim_ready_cb_t ready)
{
    lv_anim_t animation;

    lv_anim_del(zoom_dial, move_step);
    lv_obj_update_layout(zoom_dial);
    lv_obj_get_coords(zoom_dial, &move_from);
    move_to = *target;

    lv_anim_init(&animation);
    lv_anim_set_var(&animation, zoom_dial);
    lv_anim_set_exec_cb(&animation, move_step);
    lv_anim_set_values(&animation, 0, ANIMATION_END);
    lv_anim_set_time(&animation, time);
    lv_anim_set_path_cb(&animation, path);
    lv_anim_set_ready_cb(&animation, ready);
    lv_anim_start(&animation);
}

static void open_finished(lv_anim_t* animation)
{
    if (!is_dragging || (zoom_state.text[0] == 0))
    {
        show_confirmed_text();
        lv_obj_invalidate(zoom_dial);
    }
}

static void close_finished(lv_anim_t* animation)
{
    lv_obj_del_async(overlay);
    overlay = NULL;
}

static void close_zoom(void)
{
    if (is_closing)
    {
        return;
    }

    is_closing = true;
    lv_timer_del(finger_timer);
    finger_timer = NULL;
    zoom_state.text[0] = 0;
    // the next knob can be touched at once
    lv_obj_clear_flag(overlay, LV_OBJ_FLAG_CLICKABLE);
    start_move(&small_area, CLOSE_TIME_MS, lv_anim_path_ease_in, close_finished);
}

// the slider event handler sends the value to the pedal when it has settled, or at once on release
static void write_slider(int32_t value)
{
    if (value != lv_slider_get_value(linked_slider))
    {
        is_changed = true;
        lv_slider_set_value(linked_slider, value, LV_ANIM_OFF);
        lv_event_send(linked_slider, LV_EVENT_VALUE_CHANGED, NULL);
    }
}

// up is more
static void drag_to(lv_coord_t y)
{
    if (!is_dragging)
    {
        if (LV_ABS(y - last_y) < DRAG_START_PIXELS)
        {
            return;
        }

        // start from here, so that the value doesn't jump
        is_dragging = true;
        last_y = y;
        return;
    }

    exact_value += (float)(last_y - y) * (zoom_state.max - zoom_state.min) / FULL_RANGE_PIXELS;
    exact_value = LV_CLAMP((float)zoom_state.min, exact_value, (float)zoom_state.max);
    last_y = y;

    int32_t value = lroundf(exact_value);
    if (value != zoom_state.value)
    {
        if (zoom_state.text[0] == 0)
        {
            // the pointer gets shorter to make room for the text
            lv_obj_invalidate(zoom_dial);
        }
        show_turned_text(value);
    }
    display_dial_set(zoom_dial, zoom_state.min, zoom_state.max, value);
    write_slider(value);
}

// Follows the finger that opened it. LVGL sends no more events for this touch, so that nothing scrolls
static void follow_finger(lv_timer_t* timer)
{
    lv_point_t point;

    if (control_get_current_preset_index() != opened_preset)
    {
        // the value belongs to the preset before
        close_zoom();
        return;
    }
    if (finger == NULL)
    {
        return;
    }
    if (finger->proc.state == LV_INDEV_STATE_PRESSED)
    {
        lv_indev_get_point(finger, &point);
        drag_to(point.y);
        return;
    }
    if (is_changed)
    {
        lv_event_send(linked_slider, LV_EVENT_RELEASED, NULL);
    }
    else if (!is_dragging && (lv_tick_elaps(press_time) < KNOB_TAP_TIME_MS))
    {
        display_knob_tapped(linked_label);
    }
    if (stays_open)
    {
        finger = NULL;
        is_changed = false;
        is_dragging = false;
        return;
    }
    close_zoom();
}

static void overlay_pressed(lv_event_t* e)
{
    lv_point_t point;

    if (is_closing || (finger != NULL))
    {
        return;
    }

    finger = lv_indev_get_act();
    lv_indev_get_point(finger, &point);
    last_y = point.y;
    press_time = lv_tick_get();
    exact_value = lv_slider_get_value(linked_slider);
}

static void close_clicked(lv_event_t* e)
{
    close_zoom();
}

static void create_close_button(void)
{
    lv_obj_t* hint = display_create_label(overlay, "Slide up or down", COLOR_SOFT);

    lv_obj_set_style_text_font(hint, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_align(hint, LV_ALIGN_TOP_LEFT, 20, 60);
    display_create_tool(overlay, LV_SYMBOL_CLOSE, "Close", LV_HOR_RES - CLOSE_WIDTH, CLOSE_WIDTH, HEADER_HEIGHT, close_clicked);
    lv_obj_add_event_cb(overlay, overlay_pressed, LV_EVENT_PRESSED, NULL);
}

bool display_knob_zoom_is_held(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_point_t point;

    if ((code != LV_EVENT_PRESSED) && (code != LV_EVENT_PRESSING))
    {
        return false;
    }

    lv_indev_get_point(lv_indev_get_act(), &point);
    if (code == LV_EVENT_PRESSED)
    {
        press_point = point;
        press_time = lv_tick_get();
        can_open = true;
        return false;
    }

    lv_coord_t across = LV_ABS(point.x - press_point.x);
    lv_coord_t along = LV_ABS(point.y - press_point.y);
    if ((across >= DRAG_START_PIXELS) && (across > along))
    {
        can_open = false;
    }
    return can_open && ((along >= DRAG_START_PIXELS) || (lv_tick_elaps(press_time) >= HOLD_TIME_MS));
}

bool display_knob_zoom_is_open(void)
{
    return overlay != NULL;
}

void display_knob_zoom_refresh(void)
{
    if ((overlay == NULL) || is_closing)
    {
        return;
    }

    if ((control_get_current_preset_index() != opened_preset) || lv_obj_has_flag(linked_slider, LV_OBJ_FLAG_HIDDEN))
    {
        close_zoom();
    }
    else if (!is_dragging)
    {
        if ((zoom_state.text[0] != 0) && (strncmp(confirmed_text, lv_label_get_text(linked_label), sizeof(confirmed_text) - 1) != 0))
        {
            show_confirmed_text();
            lv_obj_invalidate(zoom_dial);
        }
        display_dial_set(zoom_dial, lv_slider_get_min_value(linked_slider), lv_slider_get_max_value(linked_slider),
            lv_slider_get_value(linked_slider));
    }
}

// of the knob before, which still shrinks
static void finish_closing(void)
{
    lv_anim_del(zoom_dial, move_step);
    lv_obj_del(overlay);
    overlay = NULL;
}

void display_knob_zoom_open(const tZoomTarget* target)
{
    lv_area_t zoom_area;

    if ((overlay != NULL) && !is_closing)
    {
        return;
    }
    if (overlay != NULL)
    {
        finish_closing();
    }

    const tDial* small_state = lv_obj_get_user_data(target->small_dial);
    linked_slider = target->slider;
    linked_label = target->value_label;
    exact_value = small_state->value;
    lv_snprintf(unit, sizeof(unit), "%s", lv_label_get_text(linked_label) + strspn(lv_label_get_text(linked_label), "+-.0123456789"));
    is_changed = false;
    opened_preset = control_get_current_preset_index();
    is_dragging = false;
    is_closing = false;
    zoom_state = *small_state;
    zoom_state.scale_color = COLOR_CREAM;
    zoom_state.text[0] = 0;

    // opaque from the start: the display redraws completely for every frame, and this hides everything below
    overlay = display_create_overlay(objects.settings);
    lv_obj_set_style_pad_all(overlay, 0, LV_PART_MAIN);
    display_skin_panel(overlay, target->finish, true, LV_VER_RES);

    lv_obj_get_coords(target->small_dial, &small_area);
    zoom_dial = display_dial_create(overlay, &zoom_state);
    lv_obj_clear_flag(zoom_dial, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(zoom_dial, small_area.x1, small_area.y1);
    lv_obj_set_size(zoom_dial, lv_area_get_width(&small_area), lv_area_get_height(&small_area));

    lv_obj_t* title = display_create_label(overlay, target->name, COLOR_CREAM);
    lv_obj_set_style_text_font(title, &ui_font_34, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 20, 16);

    stays_open = target->stays_open;
    if (stays_open)
    {
        create_close_button();
    }

    finger = lv_indev_get_act();
    last_y = press_point.y;
    if (finger->proc.state == LV_INDEV_STATE_PRESSED)
    {
        lv_indev_wait_release(finger);
        lv_obj_clear_state(lv_indev_get_obj_act(), LV_STATE_PRESSED);
    }
    else
    {
        // opened with a tap
        finger = NULL;
    }
    finger_timer = lv_timer_create(follow_finger, POLL_TIME_MS, NULL);

    get_zoom_area(&zoom_area);
    start_move(&zoom_area, OPEN_TIME_MS, lv_anim_path_ease_out, open_finished);
}
