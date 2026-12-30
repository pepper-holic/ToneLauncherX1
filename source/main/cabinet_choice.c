#include <stdint.h>
#include "esp_err.h"
#include "control.h"
#include "tonex_params.h"
#include "tone_backup.h"
#include "tone_origin.h"
#include "cabinet_choice.h"

#define NOT_KNOWN   0xFF

typedef struct
{
    uint16_t preset;
    uint8_t type;
} tSwitchedOff;

static tSwitchedOff switched_off = {0, NOT_KNOWN};      // the last cabinet

static float get_original_type(uint16_t preset)
{
    static float values[TONEX_PARAM_LAST];

    if (tone_origin_get(preset, tone_backup_get_synced_name(preset), values) && (values[TONEX_PARAM_CABINET_TYPE] == TONEX_CABINET_VIR))
    {
        return TONEX_CABINET_VIR;
    }
    return TONEX_CABINET_TONE_MODEL;
}

float cabinet_choice_toggle(uint16_t preset, float current)
{
    if (current != TONEX_CABINET_DISABLED)
    {
        switched_off = (tSwitchedOff){preset, (uint8_t)current};
        return TONEX_CABINET_DISABLED;
    }
    if ((switched_off.type != NOT_KNOWN) && (switched_off.preset == preset))
    {
        float type = switched_off.type;
        switched_off.type = NOT_KNOWN;
        return type;
    }
    return get_original_type(preset);
}
