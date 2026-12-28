#include "sdkconfig.h"


#include <stdint.h>
#include "esp_err.h"
#include "lvgl.h"
#include "control.h"
#include "tone_memory.h"
#include "tone_scenes.h"
#include "tone_sync.h"
#include "usb_comms.h"
#include "display_dialog.h"
#include "display_korean.h"
#include "display_lock.h"
#include "display_performance.h"
#include "display_tone_sync.h"
#include "display_widgets.h"

#define CHECK_PERIOD_MS         100
#define CHOICE_HEIGHT           72
#define TEXT_LENGTH             200
#define CHANGES_LENGTH          80

static lv_obj_t* card = NULL;
static uint16_t asked_preset;
static uint32_t shown_number = 0;
static uint32_t announced_number = 0;

static void card_deleted(lv_event_t* e)
{
    if (lv_event_get_target(e) == card)
    {
        card = NULL;
    }
}

static void close_question(void)
{
    card = NULL;
    display_dialog_close();
}

static void answer_clicked(lv_event_t* e)
{
    tToneAnswer answer = (tToneAnswer)(uintptr_t)lv_event_get_user_data(e);

    if (card != NULL)
    {
        close_question();
        usb_answer_tone_sync(asked_preset, (uint8_t)answer);
    }
}

static lv_obj_t* create_choice(lv_obj_t* parent, const char* text, lv_coord_t x, lv_coord_t width, lv_coord_t height, lv_event_cb_t callback, uint32_t value)
{
    lv_obj_t* button = display_create_button(parent, text, width, height, callback);

    lv_obj_remove_event_cb(button, callback);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, (void*)(uintptr_t)value);
    lv_obj_set_x(button, x);
    return button;
}

static void create_different(void)
{
    static char text[TEXT_LENGTH];
    char changes[CHANGES_LENGTH];

    tone_memory_describe(asked_preset, changes, sizeof(changes));
    lv_snprintf(text, sizeof(text), "%s\n%s", ui_text("It was changed without this controller."), changes);
    display_dialog_add_text(card, "The tone of this preset is different", text);

    lv_obj_t* row = display_create_box(card, 0, 0, DIALOG_WIDTH, CHOICE_HEIGHT);
    create_choice(row, "Pedal Tone", 0, DIALOG_WIDTH / 2, CHOICE_HEIGHT, answer_clicked, TONE_ANSWER_PEDAL);
    create_choice(row, "Controller Tone", DIALOG_WIDTH / 2, DIALOG_WIDTH / 2, CHOICE_HEIGHT, answer_clicked, TONE_ANSWER_CONTROLLER);
    if (tone_scenes_has_any(asked_preset))
    {
        create_choice(card, "Pedal Tone, Update Scenes Too", 0, DIALOG_WIDTH, CHOICE_HEIGHT, answer_clicked, TONE_ANSWER_PEDAL_AND_SCENES);
    }
    display_dialog_style_quiet(create_choice(card, "Later", 0, DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, answer_clicked, TONE_ANSWER_LATER));
}

static void create_replaced(void)
{
    display_dialog_add_text(card, "Another preset is here now", "Its scenes were saved for the preset before.\nClear them?");

    lv_obj_t* row = display_create_box(card, 0, 0, DIALOG_WIDTH, CHOICE_HEIGHT);
    create_choice(row, "Keep Scenes", 0, DIALOG_WIDTH / 2, CHOICE_HEIGHT, answer_clicked, TONE_ANSWER_PEDAL);
    lv_obj_t* clear = create_choice(row, "Clear Scenes", DIALOG_WIDTH / 2, DIALOG_WIDTH / 2, CHOICE_HEIGHT, answer_clicked, TONE_ANSWER_CLEAR_SCENES);
    lv_obj_set_style_bg_color(clear, lv_color_hex(COLOR_DANGER), LV_PART_MAIN);
    lv_obj_set_style_border_color(clear, lv_color_hex(COLOR_DANGER), LV_PART_MAIN);
}

static void check(lv_timer_t* timer)
{
    uint16_t preset;
    tToneMemoryResult question = tone_memory_get_question(&preset);
    uint32_t number = tone_memory_get_question_number();

    if ((card != NULL) && ((question == TONE_MEMORY_SAME) || (number != shown_number)))
    {
        // the preset was changed with a footswitch
        close_question();
    }
    if ((question == TONE_MEMORY_SAME) || (number == shown_number))
    {
        return;
    }

    // don't get in the way on stage, ask afterwards
    if (display_performance_is_open() || display_lock_is_open())
    {
        if (number != announced_number)
        {
            announced_number = number;
            display_toast(ui_text("The tone of this preset is different"));
        }
        return;
    }

    card = display_dialog_create();
    if (card == NULL)
    {
        // another question is open, try again
        return;
    }
    lv_obj_add_event_cb(card, card_deleted, LV_EVENT_DELETE, NULL);
    shown_number = number;
    asked_preset = preset;
    if (question == TONE_MEMORY_REPLACED)
    {
        create_replaced();
    }
    else
    {
        create_different();
    }
}

void display_tone_sync_init(void)
{
    lv_timer_create(check, CHECK_PERIOD_MS, NULL);
}

static void setting_clicked(lv_event_t* e)
{
    display_dialog_close();
    control_set_config_item_int(CONFIG_ITEM_TONE_SYNC, (uint32_t)(uintptr_t)lv_event_get_user_data(e));
    control_save_user_data(0);
}

void display_tone_sync_open_setting(void)
{
    static const char* const Names[TONE_SYNC_LAST] = {"Ask", "Pedal Tone", "Controller Tone"};
    lv_obj_t* dialog = display_dialog_create();

    if (dialog == NULL)
    {
        return;
    }

    display_dialog_add_text(dialog, "When the tones are different",
        "For presets that were changed without this controller.\nWhich tone do you want to use?");
    lv_obj_t* row = display_create_box(dialog, 0, 0, DIALOG_WIDTH, CHOICE_HEIGHT);
    for (uint32_t index = 0; index < TONE_SYNC_LAST; index++)
    {
        lv_coord_t left = DIALOG_WIDTH * index / TONE_SYNC_LAST;
        lv_coord_t right = DIALOG_WIDTH * (index + 1) / TONE_SYNC_LAST;
        display_style_lit(create_choice(row, Names[index], left, right - left, CHOICE_HEIGHT, setting_clicked, index),
            control_get_config_item_int(CONFIG_ITEM_TONE_SYNC) == index);
    }
    display_dialog_style_quiet(display_create_button(dialog, "Close", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}
