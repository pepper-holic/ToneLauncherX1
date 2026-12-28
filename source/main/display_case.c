#include "sdkconfig.h"


#include "lvgl.h"
#include "display_case.h"
#include "display_widgets.h"
#include "images/ui_images.h"

#define PANEL_TOP               8
#define PANEL_HEIGHT            220
#define CLOTH_TOP               238
#define CLOTH_HEIGHT            88
#define SIDE_MARGIN             12
#define PEDAL_TOP               6
#define PEDAL_HEIGHT            324
#define PEDAL_RADIUS            4
#define SCREW_MARGIN            9

void display_case_create_amplifier(lv_obj_t* tab, tFinish finish)
{
    lv_coord_t width = LV_HOR_RES - 2 * SIDE_MARGIN;
    lv_obj_t* cloth = display_create_box(tab, SIDE_MARGIN, CLOTH_TOP, width, CLOTH_HEIGHT);
    lv_obj_t* panel = display_create_box(tab, SIDE_MARGIN, PANEL_TOP, width, PANEL_HEIGHT);

    display_skin_tile(cloth, &ui_img_cloth);
    display_skin_panel(panel, finish, false, PANEL_HEIGHT);
    lv_obj_set_style_radius(panel, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(panel, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(panel, lv_color_hex(COLOR_ENGRAVED), LV_PART_MAIN);
}

static void style_edge(lv_obj_t* obj, lv_border_side_t side, lv_color_t color, lv_opa_t opacity)
{
    lv_obj_set_style_border_width(obj, 3, LV_PART_MAIN);
    lv_obj_set_style_border_side(obj, side, LV_PART_MAIN);
    lv_obj_set_style_border_color(obj, color, LV_PART_MAIN);
    lv_obj_set_style_border_opa(obj, opacity, LV_PART_MAIN);
}

void display_case_create_pedal(lv_obj_t* tab, tFinish finish)
{
    static const lv_align_t corners[] = {LV_ALIGN_TOP_LEFT, LV_ALIGN_TOP_RIGHT, LV_ALIGN_BOTTOM_LEFT, LV_ALIGN_BOTTOM_RIGHT};
    lv_coord_t width = LV_HOR_RES - 2 * SIDE_MARGIN;

    // tiles have square corners, so the case cuts them off
    lv_obj_t* pedal = display_create_box(tab, SIDE_MARGIN, PEDAL_TOP, width, PEDAL_HEIGHT);
    lv_obj_set_style_radius(pedal, PEDAL_RADIUS, LV_PART_MAIN);
    lv_obj_set_style_clip_corner(pedal, true, LV_PART_MAIN);

    lv_obj_t* paint = display_create_box(pedal, 0, 0, width, PEDAL_HEIGHT);
    display_skin_panel(paint, finish, false, PEDAL_HEIGHT);

    // cast metal: light on the upper edges, shade on the lower ones
    lv_obj_t* shade = display_create_box(tab, SIDE_MARGIN, PEDAL_TOP, width, PEDAL_HEIGHT);
    style_edge(shade, LV_BORDER_SIDE_BOTTOM | LV_BORDER_SIDE_RIGHT, lv_color_black(), LV_OPA_50);
    lv_obj_t* edge = display_create_box(tab, SIDE_MARGIN, PEDAL_TOP, width, PEDAL_HEIGHT);
    style_edge(edge, LV_BORDER_SIDE_TOP | LV_BORDER_SIDE_LEFT, lv_color_white(), LV_OPA_40);

    for (uint8_t index = 0; index < sizeof(corners) / sizeof(corners[0]); index++)
    {
        lv_obj_t* screw = lv_img_create(edge);
        lv_img_set_src(screw, &ui_img_screw);
        lv_obj_align(screw, corners[index], (index % 2) ? -SCREW_MARGIN : SCREW_MARGIN, (index / 2) ? -SCREW_MARGIN : SCREW_MARGIN);
    }
}
