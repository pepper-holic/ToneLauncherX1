#include <stdint.h>
#include <string.h>
#include "esp_err.h"
#include "control.h"
#include "setlist.h"
#include "usb_comms.h"
#include "utf8_text.h"
#include "web_setlists.h"

#define LONGEST_TEXT    256         // is cut, but not refused

static void add_song(json_gen_str_t* json, const tSetlistSong* song)
{
    json_gen_start_object(json);
    json_gen_obj_set_int(json, "PRESET", song->preset);
    json_gen_obj_set_int(json, "SCENE", song->scene);
    json_gen_obj_set_int(json, "BPM", song->bpm);
    json_gen_obj_set_int(json, "BOOST", song->boost);
    json_gen_obj_set_string(json, "TITLE", song->title);
    json_gen_end_object(json);
}

void web_setlists_build_json(json_gen_str_t* json)
{
    char name[SETLIST_TEXT_LENGTH];
    tSetlistSong song;

    json_gen_start_object(json);
    json_gen_obj_set_string(json, "CMD", "GETSETLISTS");
    json_gen_obj_set_int(json, "SELECTED", setlist_get_selected());
    json_gen_push_array(json, "LISTS");
    for (uint8_t list = 0; list < SETLIST_COUNT; list++)
    {
        setlist_get_name(list, name);
        json_gen_start_object(json);
        json_gen_obj_set_string(json, "NAME", name);
        json_gen_push_array(json, "SONGS");
        for (uint8_t index = 0; setlist_get_song_of(list, index, &song); index++)
        {
            add_song(json, &song);
        }
        json_gen_pop_array(json);
        json_gen_end_object(json);
    }
    json_gen_pop_array(json);
    json_gen_end_object(json);
}

static bool read_text(jparse_ctx_t* json, const char* key, char* text)
{
    char received[LONGEST_TEXT];

    if (json_obj_get_string(json, key, received, sizeof(received)) != OS_SUCCESS)
    {
        return false;
    }
    utf8_text_repair(received);
    utf8_text_cut(received, SETLIST_TEXT_LENGTH);
    memset((void*)text, 0, SETLIST_TEXT_LENGTH);
    memcpy((void*)text, (void*)received, strnlen(received, SETLIST_TEXT_LENGTH - 1));
    return true;
}

static bool read_number(jparse_ctx_t* json, const char* key, int limit, uint8_t* number)
{
    int value;

    if ((json_obj_get_int(json, key, &value) != OS_SUCCESS) || (value < 0) || (value >= limit))
    {
        return false;
    }
    *number = (uint8_t)value;
    return true;
}

// a page or a backup of version 0.2.1 doesn't have it
static bool read_boost(jparse_ctx_t* json, uint8_t* boost)
{
    int value;

    *boost = SONG_BOOST_KEEP;
    return (json_obj_get_int(json, "BOOST", &value) != OS_SUCCESS) || read_number(json, "BOOST", SONG_BOOST_LAST, boost);
}

// setlist_replace_list() checks the rest
static bool read_song(jparse_ctx_t* json, int index, tSetlistSong* song)
{
    if (json_arr_get_object(json, index) != OS_SUCCESS)
    {
        return false;
    }
    bool is_valid = read_number(json, "PRESET", usb_get_max_presets_for_connected_modeller(), &song->preset)
        && read_number(json, "SCENE", SETLIST_SCENES + 1, &song->scene)
        && read_number(json, "BPM", SETLIST_BPM_MAX + 1, &song->bpm)
        && read_boost(json, &song->boost)
        && read_text(json, "TITLE", song->title);
    json_arr_leave_object(json);
    return is_valid;
}

bool web_setlists_apply(jparse_ctx_t* json)
{
    static tSetlistSong songs[SETLIST_MAX];     // too large for the stack, and only the web server gets here
    char name[SETLIST_TEXT_LENGTH];
    uint8_t list;
    int count = 0;

    if (!read_number(json, "LIST", SETLIST_COUNT, &list) || !read_text(json, "NAME", name)
        || (json_obj_get_array(json, "SONGS", &count) != OS_SUCCESS))
    {
        return false;
    }

    bool is_valid = count <= SETLIST_MAX;
    for (int index = 0; is_valid && (index < count); index++)
    {
        is_valid = read_song(json, index, &songs[index]);
    }
    json_obj_leave_array(json);
    if (!is_valid || !setlist_replace_list(list, name, songs, (uint8_t)count))
    {
        return false;
    }
    control_request_save_setlist();
    return true;
}
