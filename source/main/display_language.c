#include "sdkconfig.h"


#include "lvgl.h"
#include "control.h"
#include "display_dialog.h"
#include "display_language.h"
#include "display_widgets.h"
#include "ui_language.h"

#define LANGUAGE_BUTTON_HEIGHT  96

// in both languages, as nobody can read the other one
static void language_clicked(lv_event_t* e)
{
    display_dialog_close();
    control_request_language((tLanguage)(uintptr_t)lv_event_get_user_data(e));
}

static void create_choice(lv_obj_t* row, const char* text, tLanguage language, lv_coord_t x)
{
    lv_obj_t* button = display_create_button(row, text, DIALOG_WIDTH / 2, LANGUAGE_BUTTON_HEIGHT, display_dialog_close_clicked);

    lv_obj_remove_event_cb(button, display_dialog_close_clicked);
    lv_obj_add_event_cb(button, language_clicked, LV_EVENT_CLICKED, (void*)(uintptr_t)language);
    lv_obj_set_pos(button, x, 0);
    display_style_lit(button, ui_language_get() == language);
}

void display_language_open(void)
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

    lv_obj_t* column = display_create_box(card, 0, 0, DIALOG_WIDTH, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(column, DIALOG_PADDING, LV_PART_MAIN);
    display_style_title(display_create_label(column, "언어 / Language", COLOR_TEXT));

    lv_obj_t* row = display_create_box(card, 0, 0, DIALOG_WIDTH, LANGUAGE_BUTTON_HEIGHT);
    create_choice(row, "한국어", LANGUAGE_KOREAN, 0);
    create_choice(row, "English", LANGUAGE_ENGLISH, DIALOG_WIDTH / 2);

    if (ui_language_get() != LANGUAGE_NONE)
    {
        display_dialog_style_quiet(display_create_button(card, "Close", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
    }
}
