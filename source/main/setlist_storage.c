#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "setlist.h"

#define PARTITION           "scenes"
#define NVS_NAMESPACE       "setlists"
#define NVS_KEY_SELECTED    "selected"
#define OLD_NAMESPACE       "storage"       // one list with only the presets, up to version 0.2
#define OLD_KEY             "setlist"
#define OLD_SONGS           30              // in a list, up to version 0.2.1
#define FORMAT_VERSION      2
#define FIRST_VERSION       1               // 0.2.1: fewer songs, and without the boost
#define KEY_LENGTH          8

typedef struct
{
    uint8_t version;
    uint8_t count;
    char name[SETLIST_TEXT_LENGTH];
    tSetlistSong songs[SETLIST_MAX];
} tStoredList;

typedef struct
{
    uint8_t version;
    uint8_t count;
    char name[SETLIST_TEXT_LENGTH];
    struct
    {
        uint8_t preset;
        uint8_t scene;
        uint8_t bpm;
        char title[SETLIST_TEXT_LENGTH];
    } songs[OLD_SONGS];
} tFirstList;

typedef struct
{
    uint8_t count;
    uint8_t presets[OLD_SONGS];
} tOldList;

static const char* TAG = "app_setlist";

static tStoredList Stored;                  // too large for the stack. Only the control task loads and saves
static tFirstList First;

static void make_key(uint8_t list, char* key)
{
    snprintf(key, KEY_LENGTH, "list%u", (unsigned)(list % SETLIST_COUNT));
}

// what was read is a list of version 0.2.1
static void convert_first_list(void)
{
    memcpy((void*)&First, (void*)&Stored, sizeof(First));
    memset((void*)&Stored, 0, sizeof(Stored));
    if (First.count > OLD_SONGS)
    {
        return;
    }
    Stored.version = FORMAT_VERSION;
    Stored.count = First.count;
    memcpy((void*)Stored.name, (void*)First.name, sizeof(Stored.name));
    for (uint8_t index = 0; index < First.count; index++)
    {
        tSetlistSong* song = &Stored.songs[index];

        song->preset = First.songs[index].preset;
        song->scene = First.songs[index].scene;
        song->bpm = First.songs[index].bpm;
        memcpy((void*)song->title, (void*)First.songs[index].title, sizeof(song->title));
    }
}

static bool load_list(nvs_handle_t handle, uint8_t list)
{
    char key[KEY_LENGTH];
    size_t length = sizeof(Stored);

    make_key(list, key);
    memset((void*)&Stored, 0, sizeof(Stored));
    esp_err_t err = nvs_get_blob(handle, key, (void*)&Stored, &length);
    if (err == ESP_ERR_NVS_NOT_FOUND)
    {
        return false;
    }
    if ((err == ESP_OK) && (length == sizeof(First)) && (Stored.version == FIRST_VERSION))
    {
        convert_first_list();
        length = sizeof(Stored);
    }
    if ((err != ESP_OK) || (length != sizeof(Stored)) || (Stored.version != FORMAT_VERSION)
        || !setlist_replace_list(list, Stored.name, Stored.songs, Stored.count))
    {
        ESP_LOGE(TAG, "List %d can't be used: %s", (int)list, esp_err_to_name(err));
    }
    setlist_take_unsaved(list);
    return true;
}

static void load_old_list(void)
{
    nvs_handle_t handle;
    tOldList old = {0};
    size_t length = sizeof(old);

    if (nvs_open(OLD_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    {
        return;
    }
    if ((nvs_get_blob(handle, OLD_KEY, (void*)&old, &length) == ESP_OK) && (length == sizeof(old)))
    {
        setlist_replace(old.presets, old.count);
    }
    nvs_close(handle);
}

void setlist_load(void)
{
    nvs_handle_t handle;
    uint8_t selected = 0;
    size_t length = sizeof(selected);
    bool has_first = false;

    setlist_init();
    if (nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READONLY, &handle) == ESP_OK)
    {
        has_first = load_list(handle, 0);
        for (uint8_t list = 1; list < SETLIST_COUNT; list++)
        {
            load_list(handle, list);
        }
        if (nvs_get_blob(handle, NVS_KEY_SELECTED, (void*)&selected, &length) != ESP_OK)
        {
            selected = 0;
        }
        nvs_close(handle);
    }
    if (!has_first)
    {
        load_old_list();
    }
    setlist_select(selected);
}

static esp_err_t save_list(nvs_handle_t handle, uint8_t list)
{
    char key[KEY_LENGTH];

    if (!setlist_take_unsaved(list))
    {
        return ESP_OK;
    }

    memset((void*)&Stored, 0, sizeof(Stored));
    Stored.version = FORMAT_VERSION;
    setlist_get_name(list, Stored.name);
    while ((Stored.count < SETLIST_MAX) && setlist_get_song_of(list, Stored.count, &Stored.songs[Stored.count]))
    {
        Stored.count++;
    }
    make_key(list, key);
    esp_err_t err = nvs_set_blob(handle, key, (void*)&Stored, sizeof(Stored));
    if (err != ESP_OK)
    {
        // the next save tries it again
        setlist_keep_unsaved(list);
    }
    return err;
}

esp_err_t setlist_save(void)
{
    nvs_handle_t handle;
    uint8_t selected = setlist_get_selected();
    esp_err_t err = nvs_open_from_partition(PARTITION, NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_OK)
    {
        for (uint8_t list = 0; (err == ESP_OK) && (list < SETLIST_COUNT); list++)
        {
            err = save_list(handle, list);
        }
        if (err == ESP_OK)
        {
            err = nvs_set_blob(handle, NVS_KEY_SELECTED, (void*)&selected, sizeof(selected));
        }
        if (err == ESP_OK)
        {
            err = nvs_commit(handle);
        }
        nvs_close(handle);
    }

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Save failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t setlist_clear(void)
{
    for (uint8_t list = 0; list < SETLIST_COUNT; list++)
    {
        setlist_replace_list(list, "", NULL, 0);
    }
    setlist_select(0);
    return setlist_save();
}
