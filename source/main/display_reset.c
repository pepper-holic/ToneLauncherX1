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

void display_reset_open(tToneEffect effect)
{
    char text[TEXT_LENGTH];
    lv_obj_t* card = ((uint32_t)effect < TONE_EFFECT_ALL) ? display_dialog_create() : NULL;

    if (card == NULL)
    {
        return;
    }

    effect_shown = effect;
#ifdef HAS_WS349_UI
    if (ws349_active())
    {
        ws349_card(card, "What should be reset?", "It gets the tone back that you saved.\nIf you never saved it, the one the controller saw first.");
        snprintf(text, sizeof(text), ui_text("%s only"), EffectNames[effect]);
        ws349_guard_button(ws349_key(card, 6, 108, 168, 56, "Cancel", display_dialog_close_clicked));
        ws349_guard_button(ws349_key(card, 180, 108, 210, 56, text, effect_clicked));
        lv_obj_t* all = ws349_key(card, 396, 108, 238, 56, "The whole preset", preset_clicked);
        lv_obj_set_style_text_color(lv_obj_get_child(all, 0), lv_color_hex(COLOR_DANGER_TEXT), 0);
        ws349_guard_button(all);
        return;
    }
#endif
    display_dialog_add_text(card, "What should be reset?", "It gets the tone back that you saved.\nIf you never saved it, the one the controller saw first.");
    snprintf(text, sizeof(text), ui_text("%s only"), EffectNames[effect]);
    display_dialog_add_row(card, text, COLOR_TEXT, effect_clicked);
    display_dialog_add_row(card, "The whole preset", COLOR_DANGER_TEXT, preset_clicked);
    display_dialog_style_quiet(display_create_button(card, "Cancel", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}
