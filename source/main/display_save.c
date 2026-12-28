#include "sdkconfig.h"


#include "lvgl.h"
#include "usb_comms.h"
#include "display_dialog.h"
#include "display_save.h"
#include "display_scene_row.h"
#include "display_widgets.h"

static void reset_point_clicked(lv_event_t* e)
{
    display_dialog_close();
    if (display_dialog_check_preset())
    {
        usb_request_keep_tone();
    }
}

void display_save_open(void)
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

    display_dialog_add_text(card, "Save this tone where?", "A tone that is there already is replaced.");
    lv_obj_t* box = display_create_box(card, 0, 0, DIALOG_WIDTH, SCENE_ROW_HEIGHT + DIALOG_PADDING);
    display_scene_row_create(box, &(lv_area_t){DIALOG_PADDING, 0, DIALOG_WIDTH - DIALOG_PADDING - 1, SCENE_ROW_HEIGHT - 1}, SCENE_ROW_SAVE);
    display_dialog_add_row(card, "As the tone for a reset", COLOR_TEXT, reset_point_clicked);
    display_dialog_style_quiet(display_create_button(card, "Cancel", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}
