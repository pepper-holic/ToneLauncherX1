#include "sdkconfig.h"


#include <stdint.h>
#include <string.h>
#include "esp_err.h"
#include "lvgl.h"
#include "control.h"
#include "display.h"
#include "tone_backup.h"
#include "usb_comms.h"
#include "display_backup.h"
#include "display_dialog.h"
#include "display_korean.h"

void display_backup_open(void)
{
    display_confirm("Back up all tones?", "Saves the knobs and effects of all 20 presets.\n"
        "Tone models are left out, the previous backup is replaced.", "Back Up", CONFIRM_NORMAL, usb_request_tone_backup);
}

static void restore_confirmed(void)
{
    if (display_dialog_check_preset())
    {
        usb_request_backup_restore();
    }
}

void display_backup_open_restore(void)
{
    if (!tone_backup_is_saved())
    {
        UI_ShowToast((char*)ui_text("No backup yet"));
        return;
    }

    char backup_name[MAX_PRESET_NAME_LENGTH];
    char name[MAX_PRESET_NAME_LENGTH];
    uint8_t preset = (uint8_t)control_get_current_preset_index();

    control_get_preset_name(preset, name);
    if (tone_backup_get_name(preset, backup_name) && (strcmp(name, backup_name) != 0))
    {
        static char text[MAX_PRESET_NAME_LENGTH + 120];
        lv_snprintf(text, sizeof(text), "%s\n%s", backup_name, ui_text("The backup is of this preset, that was here before."));
        display_confirm("The backup is of another preset", text, "Restore Anyway", CONFIRM_DANGER, restore_confirmed);
        return;
    }
    display_confirm("Restore this preset?", "Changes the knobs and effects of this preset to those of the backup.",
        "Restore", CONFIRM_NORMAL, restore_confirmed);
}
