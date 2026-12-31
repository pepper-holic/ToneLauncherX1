#include <stdint.h>
#include <string.h>
#include "esp_err.h"
#include "control.h"
#include "tonex_params.h"
#include "effect_clipboard.h"

// the effects have no parameter in common, so one set is enough. Protected by the lock of the parameters
static float Values[TONEX_PARAM_LAST];
static uint16_t Presets[TONE_EFFECT_ALL];
static bool HasEffect[TONE_EFFECT_ALL];

static bool get_range(tToneEffect effect, uint16_t* first, uint16_t* end)
{
    return ((uint32_t)effect < TONE_EFFECT_ALL) && tone_origin_get_range(effect, first, end);
}

bool effect_clipboard_copy(tToneEffect effect, uint16_t preset)
{
    tModellerParameter* params;
    uint16_t first;
    uint16_t end;

    if (!get_range(effect, &first, &end) || (tonex_params_get_locked_access(&params) != ESP_OK))
    {
        return false;
    }
    for (uint16_t index = first; index < end; index++)
    {
        Values[index] = params[index].Value;
    }
    Presets[effect] = preset;
    HasEffect[effect] = true;
    tonex_params_release_locked_access();
    return true;
}

bool effect_clipboard_has(tToneEffect effect, uint16_t* preset)
{
    if (((uint32_t)effect >= TONE_EFFECT_ALL) || !HasEffect[effect])
    {
        return false;
    }
    *preset = Presets[effect];
    return true;
}

bool effect_clipboard_get(tToneEffect effect, float* values)
{
    tModellerParameter* params;
    uint16_t first;
    uint16_t end;

    if (!get_range(effect, &first, &end) || !HasEffect[effect] || (tonex_params_get_locked_access(&params) != ESP_OK))
    {
        return false;
    }
    memcpy((void*)&values[first], (void*)&Values[first], (end - first) * sizeof(float));
    tonex_params_release_locked_access();
    return true;
}
