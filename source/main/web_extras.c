#include <string.h>
#include "esp_log.h"
#include "usb/usb_host.h"
#include "control.h"
#include "usb_comms.h"
#include "preset_favorites.h"
#include "setlist.h"
#include "esp_heap_caps.h"
#include "crash_record.h"
#include "event_log.h"
#include "memory_status.h"
#include "midi_actions.h"
#include "web_extras.h"

static const char* TAG = "app_web_extras";

void web_extras_build_json(json_gen_str_t* json)
{
    uint8_t preset_count = usb_get_max_presets_for_connected_modeller();
    char text[MAX_PRESET_USER_TEXT_LENGTH];

    json_gen_start_object(json);
    json_gen_obj_set_string(json, "CMD", "GETEXTRAS");

    json_gen_push_array(json, "SKINS");
    for (uint8_t preset = 0; preset < preset_count; preset++)
    {
        json_gen_arr_set_int(json, control_get_preset_skin(preset));
    }
    json_gen_pop_array(json);

    json_gen_push_array(json, "TEXTS");
    for (uint8_t preset = 0; preset < preset_count; preset++)
    {
        control_get_preset_user_text(preset, text);
        json_gen_arr_set_string(json, text);
    }
    json_gen_pop_array(json);

    // GETCONFIG clamps these for the page. A backup needs the real values: the ones above the last preset are ignored
    json_gen_push_array(json, "PC_MAP");
    for (uint8_t index = 0; index < MAX_PC_MAP; index++)
    {
        json_gen_arr_set_int(json, control_get_pc_map()[index]);
    }
    json_gen_pop_array(json);

    json_gen_push_array(json, "FAVORITES");
    for (uint8_t preset = 0; preset < preset_count; preset++)
    {
        json_gen_arr_set_int(json, preset_favorites_is_set(preset) ? 1 : 0);
    }
    json_gen_pop_array(json);

    json_gen_push_array(json, "SETLIST");
    for (uint8_t index = 0; index < setlist_get_count(); index++)
    {
        json_gen_arr_set_int(json, setlist_get(index));
    }
    json_gen_pop_array(json);

    json_gen_end_object(json);
}

static bool open_array(jparse_ctx_t* json, const char* name, int expected_count)
{
    int count = 0;

    if (json_obj_get_array(json, name, &count) != OS_SUCCESS)
    {
        return false;
    }

    if (count != expected_count)
    {
        ESP_LOGW(TAG, "%s has %d entries, not %d", name, count, expected_count);
        json_obj_leave_array(json);
        return false;
    }
    return true;
}

bool web_extras_read_pc_map(jparse_ctx_t* json, uint8_t* map, int preset_limit)
{
    for (int index = 0; index < MAX_PC_MAP; index++)
    {
        int value;

        if ((json_arr_get_int(json, index, &value) != OS_SUCCESS) || (((value < 0) || (value >= preset_limit)) && !midi_action_is_valid(value)))
        {
            ESP_LOGW(TAG, "Invalid PC map value at index %d", index);
            return false;
        }
        map[index] = (uint8_t)value;
    }
    return true;
}

static void add_crash(json_gen_str_t* json)
{
    char text[CRASH_TEXT_LENGTH];

    if (crash_record_get_text(text, sizeof(text)))
    {
        json_gen_push_object(json, "CRASH");
        json_gen_obj_set_int(json, "START", crash_record_get_start());
        json_gen_obj_set_string(json, "TEXT", text);
        json_gen_pop_object(json);
    }
}

static void add_memory(json_gen_str_t* json)
{
    tMemoryStatus status;

    memory_status_get(&status);
    json_gen_push_object(json, "MEMORY");
    json_gen_obj_set_int(json, "INTERNAL", (int)status.internal_least);
    json_gen_obj_set_int(json, "BLOCK", (int)status.internal_block);
    json_gen_obj_set_int(json, "EXTERNAL", (int)status.external_least);
    json_gen_obj_set_int(json, "STACK", (int)status.stack_least);
    json_gen_obj_set_string(json, "TASK", status.task);
    json_gen_pop_object(json);
}

void web_extras_build_events_json(json_gen_str_t* json)
{
    tLogEntry* entries = heap_caps_malloc(EVENT_LOG_SIZE * sizeof(tLogEntry), MALLOC_CAP_SPIRAM);
    uint16_t count = (entries != NULL) ? event_log_get_all(entries) : 0;

    json_gen_start_object(json);
    json_gen_obj_set_string(json, "CMD", "GETEVENTS");
    json_gen_obj_set_int(json, "START", event_log_get_start());
    json_gen_push_array(json, "EVENTS");
    for (uint16_t index = 0; index < count; index++)
    {
        json_gen_start_object(json);
        json_gen_obj_set_int(json, "TYPE", entries[index].type);
        json_gen_obj_set_int(json, "VALUE", entries[index].value);
        json_gen_obj_set_int(json, "DETAIL", entries[index].detail);
        json_gen_obj_set_int(json, "COUNT", entries[index].count);
        json_gen_obj_set_int(json, "START", entries[index].start);
        json_gen_obj_set_int(json, "SECONDS", (int)entries[index].seconds);
        json_gen_end_object(json);
    }
    json_gen_pop_array(json);
    heap_caps_free(entries);
    add_crash(json);
    add_memory(json);
    json_gen_end_object(json);
}

static bool apply_pc_map(jparse_ctx_t* json)
{
    uint8_t map[MAX_PC_MAP];

    if (!open_array(json, "PC_MAP", MAX_PC_MAP))
    {
        return false;
    }

    bool is_valid = web_extras_read_pc_map(json, map, MAX_PC_MAP);
    json_obj_leave_array(json);

    if (is_valid)
    {
        control_set_pc_map(map);
    }
    return is_valid;
}

static bool apply_setlist(jparse_ctx_t* json, int preset_count)
{
    uint8_t presets[SETLIST_MAX];
    int count = 0;
    int value;
    bool is_valid = true;

    if (json_obj_get_array(json, "SETLIST", &count) != OS_SUCCESS)
    {
        return false;
    }

    is_valid = count <= SETLIST_MAX;
    for (int index = 0; is_valid && (index < count); index++)
    {
        is_valid = (json_arr_get_int(json, index, &value) == OS_SUCCESS) && (value >= 0) && (value < preset_count);
        presets[index] = is_valid ? (uint8_t)value : 0;
    }
    json_obj_leave_array(json);

    if (is_valid && setlist_replace(presets, (uint8_t)count))
    {
        return true;
    }
    return false;
}

bool web_extras_set_note(jparse_ctx_t* json)
{
    char text[MAX_PRESET_USER_TEXT_LENGTH];
    int preset;

    if ((json_obj_get_int(json, "PRESET", &preset) != OS_SUCCESS) || (preset < 0) || (preset >= usb_get_max_presets_for_connected_modeller())
        || (json_obj_get_string(json, "TEXT", text, sizeof(text)) != OS_SUCCESS))
    {
        return false;
    }
    control_set_preset_user_text((uint8_t)preset, text);
    return true;
}

bool web_extras_apply(jparse_ctx_t* json)
{
    int preset_count = usb_get_max_presets_for_connected_modeller();
    int applied = 0;
    int value;
    char text[MAX_PRESET_USER_TEXT_LENGTH];

    if (open_array(json, "SKINS", preset_count))
    {
        for (int preset = 0; preset < preset_count; preset++)
        {
            if (json_arr_get_int(json, preset, &value) == OS_SUCCESS)
            {
                // checks the range
                control_set_preset_skin(preset, value);
            }
        }
        json_obj_leave_array(json);
        applied++;
    }

    if (open_array(json, "TEXTS", preset_count))
    {
        for (int preset = 0; preset < preset_count; preset++)
        {
            if (json_arr_get_string(json, preset, text, sizeof(text)) == OS_SUCCESS)
            {
                control_set_preset_user_text(preset, text);
            }
        }
        json_obj_leave_array(json);
        applied++;
    }

    if (open_array(json, "FAVORITES", preset_count))
    {
        for (int preset = 0; preset < preset_count; preset++)
        {
            if (json_arr_get_int(json, preset, &value) == OS_SUCCESS)
            {
                preset_favorites_set(preset, value == 1);
            }
        }
        json_obj_leave_array(json);
        applied++;
    }

    if (apply_pc_map(json))
    {
        applied++;
    }

    if (apply_setlist(json, preset_count))
    {
        applied++;
    }

    // the notes above can fill the queue
    control_save_lists();
    control_save_user_data(0);
    return applied == 5;
}
