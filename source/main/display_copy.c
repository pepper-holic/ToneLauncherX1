#include "sdkconfig.h"


#include "lvgl.h"
#include "control.h"
#include "effect_clipboard.h"
#include "tone_snapshot.h"
#include "usb_comms.h"
#include "display_copy.h"
#include "display_dialog.h"
#include "display_korean.h"
#include "display_reset.h"
#include "display_widgets.h"

#define TEXT_LENGTH     (MAX_PRESET_NAME_LENGTH + 40)

static tToneEffect effect_shown;

static void copy_clicked(lv_event_t* e)
{
    uint16_t preset = (uint16_t)control_get_current_preset_index();

    display_dialog_close();
    if (!display_dialog_check_preset())
    {
        return;
    }
    if (!tone_snapshot_is_loaded(preset) || tone_snapshot_is_restoring() || !effect_clipboard_copy(effect_shown, preset))
    {
        display_toast(ui_text("The tone is still loading. Try again."));
        return;
    }
    display_toast(ui_text("Copied. Paste it in another preset."));
}

static void paste_clicked(lv_event_t* e)
{
    display_dialog_close();
    if (display_dialog_check_preset())
    {
        usb_request_paste(effect_shown);
    }
}

void display_copy_open(tToneEffect effect)
{
    char text[TEXT_LENGTH];
    char name[MAX_PRESET_NAME_LENGTH];
    uint16_t source;
    lv_obj_t* card = ((uint32_t)effect < TONE_EFFECT_ALL) ? display_dialog_create() : NULL;

    if (card == NULL)
    {
        return;
    }

    effect_shown = effect;
    lv_snprintf(text, sizeof(text), ui_text("Copy %s"), display_reset_get_effect_name(effect));
    display_dialog_add_text(card, text, "Only the settings of this effect.\nThe copy is gone when the power goes off.");
    display_dialog_add_row(card, "Copy from this preset", COLOR_TEXT, copy_clicked);
    if (effect_clipboard_has(effect, &source))
    {
        control_get_preset_name((uint8_t)source, name);
        lv_snprintf(text, sizeof(text), ui_text("Paste here: %s"), name);
        display_dialog_add_row(card, text, COLOR_ACCENT, paste_clicked);
    }
    display_dialog_style_quiet(display_create_button(card, "Cancel", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}
