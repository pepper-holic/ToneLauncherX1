#include "sdkconfig.h"


#include "lvgl.h"
#include "display_front.h"
#include "display_plate.h"
#include "display_widgets.h"

#define PLATE_HEIGHT            50
#define AMP_PLATE_TOP           257         // on the speaker cloth
#define PEDAL_PLATE_TOP         244         // above the screws
#define LIST_NAME_WIDTH         92
#define OPEN_LIST_LINE_SPACE    22          // for fingers
#define NAME_LEFT               12

static lv_obj_t* create_plate(lv_coord_t x, lv_coord_t width)
{
    bool is_amplifier = display_front_get_finish() == FINISH_AMP;
    lv_obj_t* plate = display_create_box(display_front_get_tab(), x, is_amplifier ? AMP_PLATE_TOP : PEDAL_PLATE_TOP, width, PLATE_HEIGHT);

    display_style_sunken(plate);
    if (is_amplifier)
    {
        // or it gets lost on the dark cloth
        lv_obj_set_style_border_width(plate, 1, LV_PART_MAIN);
        lv_obj_set_style_border_color(plate, lv_color_hex(COLOR_GOLD), LV_PART_MAIN);
    }
    return plate;
}

static void add_name(lv_obj_t* plate, lv_obj_t* name)
{
    lv_obj_set_parent(name, plate);
    display_front_style_label(name, COLOR_SOFT);
    lv_obj_align(name, LV_ALIGN_LEFT_MID, NAME_LEFT, 0);
}

static lv_obj_t* create_name(lv_obj_t* plate, const char* text)
{
    lv_obj_t* name = lv_label_create(plate);

    lv_label_set_text(name, text);
    add_name(plate, name);
    return name;
}

static void style_open_list(lv_obj_t* open_list)
{
    lv_obj_set_style_radius(open_list, CORNER_RADIUS, LV_PART_MAIN);
    lv_obj_set_style_bg_color(open_list, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);
    lv_obj_set_style_border_width(open_list, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(open_list, lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
    lv_obj_set_style_text_color(open_list, lv_color_hex(COLOR_TEXT), LV_PART_MAIN);
    lv_obj_set_style_text_font(open_list, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(open_list, OPEN_LIST_LINE_SPACE, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(open_list, 16, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(open_list, OPEN_LIST_LINE_SPACE / 2, LV_PART_MAIN);
    lv_obj_set_style_text_font(open_list, &ui_font_korean_20, LV_PART_SELECTED);
    lv_obj_set_style_text_font(open_list, &ui_font_korean_20, LV_PART_SELECTED | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(open_list, lv_color_hex(COLOR_ACCENT), LV_PART_SELECTED | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(open_list, lv_color_hex(COLOR_ON_LIGHT), LV_PART_SELECTED | LV_STATE_CHECKED);
}

void display_plate_add_list(lv_obj_t* name, lv_obj_t* list, lv_coord_t x, lv_coord_t width)
{
    lv_obj_t* plate = create_plate(x, width);

    add_name(plate, name);
    lv_obj_set_parent(list, plate);
    lv_obj_set_width(list, width - LIST_NAME_WIDTH);
    lv_obj_set_height(list, LV_SIZE_CONTENT);
    lv_obj_align(list, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_ext_click_area(list, 10);
    display_front_style_label(list, COLOR_TEXT);
    lv_obj_set_style_pad_left(list, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_right(list, 14, LV_PART_MAIN);
    style_open_list(lv_dropdown_get_list(list));
    lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(list, 0, LV_PART_MAIN);
}

void display_plate_add_button(const char* name, lv_coord_t x, lv_coord_t width, lv_event_cb_t callback)
{
    lv_obj_t* plate = create_plate(x, width);

    lv_obj_align(create_name(plate, name), LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(plate, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_pad_top(plate, 2 * PRESS_DEPTH, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_event_cb(plate, callback, LV_EVENT_CLICKED, NULL);
}
