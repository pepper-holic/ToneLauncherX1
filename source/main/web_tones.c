#include <stdint.h>
#include <math.h>
#include "esp_log.h"
#include "esp_err.h"
#include "control.h"
#include "tone_backup.h"
#include "tone_scenes.h"
#include "tonex_params.h"
#include "web_tones.h"

#define PRESET_TONES    (1 + TONE_SCENE_COUNT)      // the backup and the scenes

static const char* TAG = "app_web_tones";

// too large for the stack, and only the web server gets here
static float Values[PRESET_TONES][TONEX_PARAM_LAST];

void web_tones_build_state_json(json_gen_str_t* json)
{
    json_gen_start_object(json);
    json_gen_obj_set_string(json, "CMD", "GETTONESTATE");
    json_gen_obj_set_int(json, "PRESETS", TONE_BACKUP_PRESETS);
    json_gen_obj_set_int(json, "SAVED", tone_backup_is_saved() ? 1 : 0);
    json_gen_obj_set_int(json, "READING", tone_backup_is_reading() ? 1 : 0);
    json_gen_obj_set_int(json, "COUNT", (int)tone_backup_get_count());
    json_gen_obj_set_int(json, "STORED", (int)control_get_tone_file_state());
    json_gen_end_object(json);
}

void web_tones_build_reply_json(json_gen_str_t* json, const char* command, bool is_good)
{
    json_gen_start_object(json);
    json_gen_obj_set_string(json, "CMD", command);
    json_gen_obj_set_int(json, "OK", is_good ? 1 : 0);
    json_gen_end_object(json);
}

static void add_values(json_gen_str_t* json, const float* values)
{
    for (uint16_t index = 0; index < TONEX_PARAM_LAST; index++)
    {
        json_gen_arr_set_float(json, values[index]);
    }
}

static bool read_preset(jparse_ctx_t* json, uint16_t* preset)
{
    int value;

    if ((json_obj_get_int(json, "PRESET", &value) != OS_SUCCESS) || (value < 0) || (value >= TONE_BACKUP_PRESETS))
    {
        return false;
    }
    *preset = (uint16_t)value;
    return true;
}

bool web_tones_build_json(json_gen_str_t* json, jparse_ctx_t* request)
{
    char name[MAX_PRESET_NAME_LENGTH];
    uint16_t preset;

    if (!read_preset(request, &preset) || !tone_backup_get(preset, Values[0]) || !tone_backup_get_name(preset, name))
    {
        web_tones_build_reply_json(json, "GETTONES", false);
        return false;
    }

    json_gen_start_object(json);
    json_gen_obj_set_string(json, "CMD", "GETTONES");
    json_gen_obj_set_int(json, "OK", 1);
    json_gen_obj_set_int(json, "PRESET", preset);
    json_gen_obj_set_string(json, "NAME", name);
    json_gen_push_array(json, "TONE");
    add_values(json, Values[0]);
    json_gen_pop_array(json);
    json_gen_push_array(json, "SCENES");
    for (uint8_t scene = 0; scene < TONE_SCENE_COUNT; scene++)
    {
        json_gen_start_array(json);
        if (tone_scenes_get(preset, scene, Values[1]))
        {
            add_values(json, Values[1]);
        }
        json_gen_end_array(json);
    }
    json_gen_pop_array(json);
    json_gen_end_object(json);
    return true;
}

// of the array that is open
static bool read_values(jparse_ctx_t* json, int count, float* values)
{
    if (count != TONEX_PARAM_LAST)
    {
        return false;
    }
    for (int index = 0; index < count; index++)
    {
        if ((json_arr_get_float(json, index, &values[index]) != OS_SUCCESS) || !isfinite(values[index]))
        {
            return false;
        }
    }
    return true;
}

static bool limit_values(uint8_t tones)
{
    tModellerParameter* params;

    if (tonex_params_get_locked_access(&params) != ESP_OK)
    {
        return false;
    }
    for (uint8_t tone = 0; tone < tones; tone++)
    {
        for (uint16_t index = 0; index < TONEX_PARAM_LAST; index++)
        {
            Values[tone][index] = fminf(fmaxf(Values[tone][index], params[index].Min), params[index].Max);
        }
    }
    tonex_params_release_locked_access();
    return true;
}

static bool read_tone(jparse_ctx_t* json)
{
    int count = 0;

    if (json_obj_get_array(json, "TONE", &count) != OS_SUCCESS)
    {
        return false;
    }
    bool is_valid = read_values(json, count, Values[0]);
    json_obj_leave_array(json);
    return is_valid;
}

// an empty array stands for a scene that isn't saved
static bool read_scenes(jparse_ctx_t* json, uint8_t* saved)
{
    int scenes = 0;

    if (json_obj_get_array(json, "SCENES", &scenes) != OS_SUCCESS)
    {
        return false;
    }
    bool is_valid = scenes == TONE_SCENE_COUNT;
    *saved = 0;
    for (int scene = 0; is_valid && (scene < TONE_SCENE_COUNT); scene++)
    {
        int count = 0;

        is_valid = json_arr_get_array(json, scene) == OS_SUCCESS;
        if (!is_valid)
        {
            break;
        }
        count = json->cur->size;
        if (count > 0)
        {
            is_valid = read_values(json, count, Values[1 + scene]);
            *saved |= 1 << scene;
        }
        json_arr_leave_array(json);
    }
    json_obj_leave_array(json);
    return is_valid;
}

bool web_tones_apply(jparse_ctx_t* json)
{
    char name[MAX_PRESET_NAME_LENGTH] = "";
    uint16_t preset;
    uint8_t saved;

    // nothing is changed before all of it was checked
    if (tone_backup_is_reading() || !read_preset(json, &preset) || (json_obj_get_string(json, "NAME", name, sizeof(name)) != OS_SUCCESS)
        || !read_tone(json) || !read_scenes(json, &saved))
    {
        ESP_LOGW(TAG, "Tones refused");
        return false;
    }
    for (uint8_t scene = 0; scene < TONE_SCENE_COUNT; scene++)
    {
        for (uint16_t index = 0; ((saved & (1 << scene)) == 0) && (index < TONEX_PARAM_LAST); index++)
        {
            Values[1 + scene][index] = 0.0f;
        }
    }
    return limit_values(PRESET_TONES) && tone_backup_set(preset, name, Values[0]) && tone_scenes_set(preset, saved, Values[1]);
}
