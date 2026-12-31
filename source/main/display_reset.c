#include <stdio.h>
#include "sdkconfig.h"


#include "lvgl.h"
#include "usb_comms.h"
#include "display_dialog.h"
#include "display_korean.h"
#include "display_reset.h"
#include "display_widgets.h"
#include "display_ws349.h"

#define TEXT_LENGTH             40

static const char* const EffectNames[TONE_EFFECT_ALL] =
{
    [TONE_EFFECT_GATE] = "Gate",
    [TONE_EFFECT_COMP] = "Comp",
    [TONE_EFFECT_AMP] = "Amp",
    [TONE_EFFECT_EQ] = "EQ",
    [TONE_EFFECT_MOD] = "Mod",
    [TONE_EFFECT_DELAY] = "Delay",
    [TONE_EFFECT_REVERB] = "Reverb",
};

static tToneEffect effect_shown;

const char* display_reset_get_effect_name(tToneEffect effect)
{
    return ((uint32_t)effect < TONE_EFFECT_ALL) ? EffectNames[effect] : "";
}

static void reset_effect(tToneEffect effect)
{
    display_dialog_close();
    if (display_dialog_check_preset())
    {
        usb_request_effect_reset(effect);
    }
}

static void effect_clicked(lv_event_t* e)
{
    reset_effect(effect_shown);
}

static void preset_clicked(lv_event_t* e)
{
    reset_effect(TONE_EFFECT_ALL);
}

static void selected_clicked(lv_event_t* e)
{
    display_dialog_close();
    if (display_dialog_check_preset())
    {
        usb_request_tone_restore();
    }
}

#ifdef HAS_WS349_UI
static void create_strip_choice(lv_obj_t* card, int x, int width, const char* text, lv_event_cb_t callback)
{
    lv_obj_t* key = ws349_key(card, x, 108, width, 56, text, callback);
    lv_obj_t* label = lv_obj_get_child(key, 0);

    lv_obj_set_style_text_font(label, &strip_compact, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(label, strip_x(width - 12));
    ws349_guard_button(key);
}
#endif

void display_reset_open(tToneEffect effect)
{
    char text[TEXT_LENGTH];
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

    effect_shown = effect;
#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        ws349_card(card, "Go back to which tone?", "The reference tone is chosen with Save.\nIf you never did, it is the one the controller saw first.");
        ws349_guard_button(ws349_key(card, 526, 5, 108, 44, "Cancel", display_dialog_close_clicked));
        create_strip_choice(card, 6, 205, "Tone before the changes", selected_clicked);
        if ((uint32_t)effect < TONE_EFFECT_ALL)
        {
            snprintf(text, sizeof(text), ui_text("Reference tone: %s only"), EffectNames[effect]);
            create_strip_choice(card, 217, 206, text, effect_clicked);
        }
        create_strip_choice(card, 429, 205, "Reference tone: whole preset", preset_clicked);
        return;
    }
#endif
    display_dialog_add_text(card, "Go back to which tone?", "The reference tone is chosen with Save.\nIf you never did, it is the one the controller saw first.");
    display_dialog_add_row(card, "Tone before the changes", COLOR_TEXT, selected_clicked);
    if ((uint32_t)effect < TONE_EFFECT_ALL)
    {
        snprintf(text, sizeof(text), ui_text("Reference tone: %s only"), EffectNames[effect]);
        display_dialog_add_row(card, text, COLOR_TEXT, effect_clicked);
    }
    display_dialog_add_row(card, "Reference tone: whole preset", COLOR_TEXT, preset_clicked);
    display_dialog_style_quiet(display_create_button(card, "Cancel", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}
