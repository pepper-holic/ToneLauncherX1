/*
 Question and message boxes
*/

#include "sdkconfig.h"


#include <string.h>
#include "lvgl.h"
#include "control.h"
#include "display_dialog.h"
#include "display_ws349.h"
#include "ui_language.h"
#include "display_korean.h"
#include "display_tool.h"
#include "display_widgets.h"
#include "fonts/ui_fonts.h"

#define DIALOG_LINE_SPACE       8
#define TITLE_GAP               14
#define BUTTON_GAP              1
#define TOAST_TIME              3000        // msec
#define TOAST_TOP               14
#define TOAST_STRIPE            6

static void (*confirm_callback)(void);
static lv_obj_t* backdrop = NULL;
static lv_obj_t* toast = NULL;
static uint32_t opened_preset;

void display_dialog_close(void)
{
    if (backdrop != NULL)
    {
        // async, as this is called from an event of one of its children
        lv_obj_del_async(backdrop);
        backdrop = NULL;
    }
}

bool display_check_preset(uint32_t preset)
{
    if (control_get_current_preset_index() == preset)
    {
        return true;
    }
    display_toast(ui_text("Preset changed. Try again."));
    return false;
}

bool display_dialog_check_preset(void)
{
    return display_check_preset(opened_preset);
}

void display_dialog_close_clicked(lv_event_t* e)
{
    display_dialog_close();
}

static void confirm_clicked(lv_event_t* e)
{
    if (lv_event_get_code(e) == LV_EVENT_READY) lv_indev_wait_release(lv_indev_get_act());
    if (backdrop != NULL)
    {
        display_dialog_close();
        confirm_callback();
    }
}

void display_dialog_add_text(lv_obj_t* card, const char* title, const char* text)
{
    lv_obj_t* column = display_create_box(card, 0, 0, DIALOG_WIDTH, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(column, DIALOG_PADDING, LV_PART_MAIN);
    lv_obj_set_style_pad_row(column, TITLE_GAP, LV_PART_MAIN);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);

    display_style_title(display_create_label(column, title, COLOR_TEXT));

    lv_obj_t* body = display_create_label(column, text, COLOR_SOFT);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_style_text_font(body, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(body, DIALOG_LINE_SPACE, LV_PART_MAIN);
}

void display_dialog_style_quiet(lv_obj_t* button)
{
    display_style_flat(button);
    lv_obj_set_style_border_width(button, 1, LV_PART_MAIN);
    lv_obj_set_style_border_side(button, LV_BORDER_SIDE_TOP, LV_PART_MAIN);
    lv_obj_set_style_text_font(lv_obj_get_child(button, 0), &ui_font_korean_20, LV_PART_MAIN);
}

lv_obj_t* display_dialog_add_row(lv_obj_t* card, const char* text, uint32_t color, lv_event_cb_t callback)
{
    lv_obj_t* button = display_create_button(card, text, DIALOG_WIDTH, DIALOG_ROW_HEIGHT, callback);
    lv_obj_t* label = lv_obj_get_child(button, 0);

    display_dialog_style_quiet(button);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, DIALOG_PADDING, 0);
    return button;
}

// both fill the lower edge of the box
static void create_buttons(lv_obj_t* card, const char* confirm_text, tConfirmKind kind)
{
    lv_coord_t width = (DIALOG_WIDTH - BUTTON_GAP) / 2;
    lv_obj_t* row = display_create_box(card, 0, 0, DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT);

    lv_obj_t* cancel = display_create_button(row, "Cancel", width, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked);
    display_dialog_style_quiet(cancel);
    lv_obj_align(cancel, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t* confirm = display_create_button(row, confirm_text, DIALOG_WIDTH - BUTTON_GAP - width, DIALOG_BUTTON_HEIGHT, confirm_clicked);
    lv_obj_align(confirm, LV_ALIGN_RIGHT_MID, 0, 0);
    if (kind == CONFIRM_DANGER)
    {
        lv_obj_set_style_bg_color(confirm, lv_color_hex(COLOR_DANGER), LV_PART_MAIN);
        lv_obj_set_style_border_color(confirm, lv_color_hex(COLOR_DANGER), LV_PART_MAIN);
    }
    else
    {
        display_style_lit(confirm, true);
    }
}

lv_obj_t* display_dialog_create(void)
{
    if (backdrop != NULL)
    {
        return NULL;
    }

    // takes all touches that miss the buttons
    opened_preset = control_get_current_preset_index();
    backdrop = display_create_box(lv_layer_top(), 0, 0, LV_HOR_RES, LV_VER_RES);
    lv_obj_add_flag(backdrop, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(backdrop, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(backdrop, LV_OPA_70, LV_PART_MAIN);

    lv_obj_t* card = display_create_box(backdrop, 0, 0, DIALOG_WIDTH, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(card, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_outline_width(card, 1, LV_PART_MAIN);
    lv_obj_set_style_outline_color(card, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_align(card, LV_ALIGN_CENTER, 0, 0);
    return card;
}

#ifdef HAS_WS349_UI
void ws349_card(lv_obj_t* card, const char* title, const char* body)
{
    lv_obj_set_layout(card, 0);
    lv_obj_set_size(card, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x0d1012), 0);
    lv_obj_set_style_outline_width(card, 0, 0);
    ws349_text(card, title, 14, 15, COLOR_TEXT);
    if (body)
    {
        lv_obj_t* label = ws349_text(card, body, 14, 49, COLOR_SOFT);
        lv_obj_set_width(label, strip_x(612));
        lv_obj_set_style_text_font(label, &strip_compact, 0);
    }
}

static void strip_question(lv_obj_t* card, const char* title, const char* text,
                           const char* action, bool danger)
{
    lv_obj_set_layout(card, 0);
    lv_obj_set_size(card, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x0d1012), 0);
    lv_obj_set_style_outline_width(card, 0, 0);

    lv_obj_t* icon = display_create_box(card, strip_x(20), strip_y(16), strip_x(26), strip_y(26));
    lv_obj_set_style_bg_color(icon, lv_color_hex(danger ? COLOR_DANGER_TEXT : COLOR_ACCENT), 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(icon, LV_RADIUS_CIRCLE, 0);
    lv_obj_center(ws349_text(icon, danger ? "!" : "?", 0, 0, COLOR_ON_LIGHT));
    ws349_text(card, title, 57, 16, COLOR_TEXT);
    lv_obj_t* body = ws349_text(card, text, 57, 48, COLOR_SOFT);
    lv_obj_set_style_text_font(body, &strip_compact, 0);
    lv_obj_set_style_text_line_space(body, strip_y(2), 0);
    lv_obj_set_width(body, strip_x(574));

    ws349_guard_button(ws349_key(card, 10, 108, 306, 54, "Cancel", display_dialog_close_clicked));
    lv_obj_t* button = ws349_key(card, 324, 108, 306, 54, action, confirm_clicked);
    lv_obj_set_style_bg_color(button, lv_color_hex(danger ? COLOR_DANGER : 0x16613f), 0);
    if (danger)
    {
        lv_obj_t* label = lv_obj_get_child(button, 0);
        lv_label_set_text_fmt(label, "%s %s", ui_language_is_english() ? "Hold to" : "길게 눌러", ui_text(action));
        lv_obj_remove_event_cb(button, confirm_clicked);
        ws349_hold_key(button, confirm_clicked);
        // Sliding off the button must cancel a destructive hold.
        lv_obj_clear_flag(button, LV_OBJ_FLAG_PRESS_LOCK);
    }
    else ws349_guard_button(button);
}
#endif

void display_confirm(const char* title, const char* text, const char* confirm_text, tConfirmKind kind, void (*on_confirm)(void))
{
    lv_obj_t* card = display_dialog_create();

    if (card != NULL)
    {
        confirm_callback = on_confirm;
#ifdef HAS_WS349_UI
        if (ws349_active())
        {
            strip_question(card, title, text, confirm_text, kind == CONFIRM_DANGER);
            return;
        }
#endif
        display_dialog_add_text(card, title, text);
        create_buttons(card, confirm_text, kind);
    }
}

static void toast_deleted(lv_event_t* e)
{
    // an older one can go after the next one was made
    if (lv_event_get_target(e) == toast)
    {
        toast = NULL;
    }
}

#ifdef HAS_WS349_UI
static void countdown(void* line, int32_t width)
{
    lv_obj_set_width(line, width);
}

lv_obj_t* ws349_toast(const char* text, const char* number, uint32_t duration)
{
    uint32_t color = COLOR_ACCENT;
    const char* mark = "i";
    if (number) color = COLOR_SECOND;
    else if (!strcmp(text, ui_text("The pedal doesn't respond")) ||
             !strcmp(text, ui_text("Scene not saved")) || !strcmp(text, ui_text("Not saved")))
    {
        color = COLOR_DANGER_TEXT;
        mark = "!";
    }
    else if (!strcmp(text, ui_text("Connect the pedal first")) ||
             !strcmp(text, ui_text("The tone is still loading. Try again.")))
    {
        color = 0xffcf78;
        mark = "!";
    }

    if (toast) lv_obj_del(toast);
    toast = display_create_box(lv_layer_sys(), 0, 0, LV_HOR_RES, strip_y(48));
    lv_obj_add_event_cb(toast, toast_deleted, LV_EVENT_DELETE, NULL);
    lv_obj_set_style_bg_color(toast, lv_color_hex(0x132025), 0);
    lv_obj_set_style_bg_opa(toast, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(toast, strip_x(6), 0);
    lv_obj_set_style_border_side(toast, LV_BORDER_SIDE_LEFT, 0);
    lv_obj_set_style_border_color(toast, lv_color_hex(color), 0);
    if (number) ws349_text(toast, number, 14, 13, color);
    else
    {
        lv_obj_t* badge = display_create_box(toast, strip_x(14), strip_y(12), strip_x(24), strip_y(24));
        lv_obj_set_style_bg_color(badge, lv_color_hex(color), 0);
        lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(badge, LV_RADIUS_CIRCLE, 0);
        lv_obj_center(ws349_text(badge, mark, 0, 0, COLOR_ON_LIGHT));
    }
    lv_obj_t* label = ws349_text(toast, text, 50, 13, COLOR_TEXT);
    lv_obj_set_size(label, strip_x(574), strip_small.line_height);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);

    lv_obj_t* line = display_create_box(toast, 0, strip_y(45), 0, strip_y(3));
    lv_obj_set_style_bg_color(line, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, line);
    lv_anim_set_exec_cb(&anim, countdown);
    lv_anim_set_values(&anim, strip_x(634), 0);
    lv_anim_set_time(&anim, duration);
    lv_anim_start(&anim);
    lv_obj_del_delayed(toast, duration);
    return label;
}
#endif

lv_obj_t* display_toast(const char* text)
{
#ifdef HAS_WS349_UI
    if (ws349_active()) return ws349_toast(text, NULL, TOAST_TIME);
#endif
    if (toast != NULL)
    {
        lv_obj_del(toast);
    }

    toast = display_create_box(lv_layer_sys(), 0, 0, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(toast, LV_ALIGN_TOP_MID, 0, TOAST_TOP);
    lv_obj_set_style_bg_color(toast, lv_color_hex(COLOR_CREAM), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(toast, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(toast, TOAST_STRIPE, LV_PART_MAIN);
    lv_obj_set_style_border_side(toast, LV_BORDER_SIDE_LEFT, LV_PART_MAIN);
    lv_obj_set_style_border_color(toast, lv_color_hex(COLOR_ACCENT), LV_PART_MAIN);
    lv_obj_set_style_pad_hor(toast, 24, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(toast, 14, LV_PART_MAIN);
    lv_obj_add_event_cb(toast, toast_deleted, LV_EVENT_DELETE, NULL);

    lv_obj_t* label = display_create_label(toast, text, COLOR_ON_LIGHT);
    lv_obj_del_delayed(toast, TOAST_TIME);
    return label;
}
