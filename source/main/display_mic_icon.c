#include "sdkconfig.h"


#include <math.h>
#include "lvgl.h"
#include "display_mic_icon.h"
#include "display_widgets.h"
#include "mic_perspective.h"
#include "images/ui_images.h"

#define TYPE_COUNT              3
#define PICTURE_UNIT            22.0f       // the pictures are made for this size, further away they are smaller
#define BADGE_SIZE              26
#define MARGIN                  3
#define SPOT_RADIUS             6
#define HALF_TURN               1800        // 0.1 degrees

#define COLOR_OUTLINE           0x101010

typedef struct
{
    const lv_img_dsc_t* picture;
    lv_point_t capsule;                     // where it picks up the sound, pixel of the picture
    lv_point_t badge;
    bool is_hanging;                        // upside down, so that the body is above the grid
} tLook;

// in the order of the parameter
static const tLook Looks[TYPE_COUNT] =
{
    {&ui_img_mic_condenser, {33, 32}, {33, 86}, true},
    {&ui_img_mic_dynamic, {98, 18}, {62, 43}, false},
    {&ui_img_mic_ribbon, {24, 40}, {24, 92}, true},
};

static void draw_box(lv_draw_ctx_t* draw, lv_point_t center, float left, float top, float right, float bottom, uint32_t color, lv_coord_t radius)
{
    lv_draw_rect_dsc_t box;
    lv_area_t area = {center.x + lroundf(left), center.y + lroundf(top), center.x + lroundf(right), center.y + lroundf(bottom)};

    lv_draw_rect_dsc_init(&box);
    box.bg_color = lv_color_hex(color);
    box.border_color = lv_color_hex(COLOR_OUTLINE);
    box.border_width = 1;
    box.radius = radius;
    lv_draw_rect(draw, &box, &area);
}

static void draw_badge(lv_draw_ctx_t* draw, lv_point_t center, const tMicIcon* icon)
{
    const lv_coord_t half = BADGE_SIZE / 2;
    char text[] = {'0' + icon->number, 0};
    lv_draw_label_dsc_t label;
    lv_area_t area = {center.x - half, center.y - 11, center.x + half, center.y + half};

    draw_box(draw, center, -half, -half, half, half, icon->color, LV_RADIUS_CIRCLE);
    lv_draw_label_dsc_init(&label);
    label.font = &ui_font_korean_20;
    label.color = lv_color_black();
    label.align = LV_TEXT_ALIGN_CENTER;
    lv_draw_label(draw, &label, &area, text, NULL);
}

static float get_zoom(tMicPoint place)
{
    return fminf(place.unit / PICTURE_UNIT, 1.0f);
}

static const tLook* get_look(const tMicIcon* icon)
{
    return &Looks[(icon->type < TYPE_COUNT) ? icon->type : 0];
}

static void draw_picture(lv_draw_ctx_t* draw, lv_point_t capsule, const tLook* look, float zoom)
{
    lv_draw_img_dsc_t image;
    lv_area_t area = {.x1 = capsule.x - look->capsule.x, .y1 = capsule.y - look->capsule.y};

    area.x2 = area.x1 + look->picture->header.w - 1;
    area.y2 = area.y1 + look->picture->header.h - 1;
    lv_draw_img_dsc_init(&image);
    image.zoom = lroundf(zoom * LV_IMG_ZOOM_NONE);
    image.angle = look->is_hanging ? HALF_TURN : 0;
    image.pivot = look->capsule;
    image.antialias = 1;
    lv_draw_img(draw, &image, &area, look->picture);
}

static void draw_icon(lv_event_t* e)
{
    lv_draw_ctx_t* draw = lv_event_get_draw_ctx(e);
    const tMicIcon* icon = lv_event_get_user_data(e);
    const lv_obj_t* parent = lv_obj_get_parent(icon->obj);
    tMicPoint place = mic_perspective_project(mic_perspective_get_place(icon->x, icon->z, 0));
    lv_point_t capsule = {parent->coords.x1 + lroundf(place.x), parent->coords.y1 + lroundf(place.y)};
    lv_point_t badge = {parent->coords.x1 + icon->badge.x, parent->coords.y1 + icon->badge.y};

    draw_picture(draw, capsule, get_look(icon), get_zoom(place));
    draw_box(draw, capsule, -SPOT_RADIUS, -SPOT_RADIUS, SPOT_RADIUS, SPOT_RADIUS, icon->color, LV_RADIUS_CIRCLE);
    draw_badge(draw, badge, icon);
}

void display_mic_icon_update(tMicIcon* icon)
{
    tMicPoint place = mic_perspective_project(mic_perspective_get_place(icon->x, icon->z, 0));
    const tLook* look = get_look(icon);
    float side = look->is_hanging ? -1.0f : 1.0f;
    float zoom = get_zoom(place) * side;
    lv_coord_t width = look->picture->header.w;
    lv_coord_t height = look->picture->header.h;
    lv_coord_t left = look->is_hanging ? width - look->capsule.x : look->capsule.x;
    lv_coord_t top = look->is_hanging ? height - look->capsule.y : look->capsule.y;

    icon->badge.x = lroundf(place.x + (look->badge.x - look->capsule.x) * zoom);
    icon->badge.y = lroundf(place.y + (look->badge.y - look->capsule.y) * zoom);
    lv_obj_set_pos(icon->obj, lroundf(place.x) - left - MARGIN, lroundf(place.y) - top - MARGIN);
    lv_obj_set_size(icon->obj, width + 2 * MARGIN, height + 2 * MARGIN);
    lv_obj_invalidate(icon->obj);
}

void display_mic_icon_create(lv_obj_t* parent, tMicIcon* icon)
{
    icon->obj = display_create_box(parent, 0, 0, 1, 1);
    lv_obj_add_event_cb(icon->obj, draw_icon, LV_EVENT_DRAW_MAIN, icon);
    display_mic_icon_update(icon);
}
