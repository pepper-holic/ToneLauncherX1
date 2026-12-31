#include "sdkconfig.h"


#include "lvgl.h"
#include "setlist.h"
#include "display_dialog.h"
#include "display_korean.h"
#include "display_setlists.h"
#include "display_widgets.h"

#define TEXT_LENGTH     (SETLIST_TEXT_LENGTH + 16)

static void (*chosen_callback)(void);

void display_setlists_get_name(uint8_t list, char* text, size_t size)
{
    char name[SETLIST_TEXT_LENGTH];

    setlist_get_name(list, name);
    if (name[0] != 0)
    {
        lv_snprintf(text, size, "%d. %s", list + 1, name);
    }
    else
    {
        lv_snprintf(text, size, "%s %d", ui_text("Setlist"), list + 1);
    }
}

static void list_clicked(lv_event_t* e)
{
    uint8_t list = (uint8_t)(uintptr_t)lv_obj_get_user_data(lv_event_get_target(e));

    display_dialog_close();
    if (list != setlist_get_selected())
    {
        setlist_select(list);
        chosen_callback();
    }
}

static void add_list(lv_obj_t* card, uint8_t list)
{
    char text[TEXT_LENGTH];

    display_setlists_get_name(list, text, sizeof(text));
    lv_obj_t* row = display_dialog_add_row(card, text, (list == setlist_get_selected()) ? COLOR_ACCENT : COLOR_TEXT, list_clicked);
    lv_obj_set_user_data(row, (void*)(uintptr_t)list);
    // the names can have any letter, and only this size has them all
    lv_obj_set_style_text_font(lv_obj_get_child(row, 0), &ui_font_korean_20, LV_PART_MAIN);

    lv_snprintf(text, sizeof(text), ui_text("%d songs"), setlist_get_count_of(list));
    lv_obj_t* count = display_create_label(row, text, COLOR_MUTED);
    lv_obj_set_style_text_font(count, &ui_font_korean_20, LV_PART_MAIN);
    lv_obj_align(count, LV_ALIGN_RIGHT_MID, -DIALOG_PADDING, 0);
}

void display_setlists_open(void (*on_chosen)(void))
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

    chosen_callback = on_chosen;
    lv_obj_t* column = display_create_box(card, 0, 0, DIALOG_WIDTH, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(column, DIALOG_PADDING, LV_PART_MAIN);
    display_style_title(display_create_label(column, "Which setlist?", COLOR_TEXT));
    for (uint8_t list = 0; list < SETLIST_COUNT; list++)
    {
        add_list(card, list);
    }
    display_dialog_style_quiet(display_create_button(card, "Cancel", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}
