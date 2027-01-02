#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_heap_caps.h"
#include "control.h"
#include "setlist.h"

typedef struct
{
    uint8_t count;
    char name[SETLIST_TEXT_LENGTH];
    tSetlistSong songs[SETLIST_MAX];
} tSetlist;

static portMUX_TYPE Mux = portMUX_INITIALIZER_UNLOCKED;
static tSetlist SmallList;          // if there is no memory for all of them
static tSetlist* Lists = &SmallList;    // the display changes them, the control task goes through one
static uint8_t ListCount = 1;
static uint8_t Selected = 0;
static bool IsUnsaved[SETLIST_COUNT];
static uint32_t Version = 0;
static int Position = -1;
static bool IsStarted = false;

static bool is_song_valid(const tSetlistSong* song)
{
    return (song->preset < MAX_SUPPORTED_PRESETS) && (song->scene <= SETLIST_SCENES) && (song->boost < SONG_BOOST_LAST)
        && ((song->bpm == 0) || ((song->bpm >= SETLIST_BPM_MIN) && (song->bpm <= SETLIST_BPM_MAX)));
}

static bool are_songs_valid(const tSetlistSong* songs, uint8_t count)
{
    bool is_valid = count <= SETLIST_MAX;

    for (uint8_t index = 0; is_valid && (index < count); index++)
    {
        is_valid = is_song_valid(&songs[index]);
    }
    return is_valid;
}

static void copy_text(char* dest, const char* text)
{
    size_t length = strnlen(text, SETLIST_TEXT_LENGTH - 1);

    memcpy((void*)dest, (const void*)text, length);
    memset((void*)&dest[length], 0, SETLIST_TEXT_LENGTH - length);
}

// only while it is locked
static void changed(uint8_t list)
{
    IsUnsaved[list] = true;
    Version++;
}

static void rewind_list(void)
{
    Position = -1;
    IsStarted = false;
}

void setlist_init(void)
{
    if (ListCount < SETLIST_COUNT)
    {
        tSetlist* lists = heap_caps_calloc(SETLIST_COUNT, sizeof(tSetlist), MALLOC_CAP_SPIRAM);

        if (lists != NULL)
        {
            Lists = lists;
            ListCount = SETLIST_COUNT;
        }
    }
    memset((void*)Lists, 0, ListCount * sizeof(tSetlist));
    memset((void*)IsUnsaved, 0, sizeof(IsUnsaved));
    Selected = 0;
    rewind_list();
    Version++;
}

bool setlist_take_unsaved(uint8_t list)
{
    portENTER_CRITICAL(&Mux);
    bool is_unsaved = IsUnsaved[list];
    IsUnsaved[list] = false;
    portEXIT_CRITICAL(&Mux);
    return is_unsaved;
}

void setlist_keep_unsaved(uint8_t list)
{
    IsUnsaved[list] = true;
}

uint8_t setlist_get_selected(void)
{
    return Selected;
}

void setlist_select(uint8_t list)
{
    portENTER_CRITICAL(&Mux);
    if ((list < ListCount) && (list != Selected))
    {
        Selected = list;
        rewind_list();
        Version++;
    }
    portEXIT_CRITICAL(&Mux);
}

void setlist_get_name(uint8_t list, char* name)
{
    name[0] = 0;
    if (list < ListCount)
    {
        portENTER_CRITICAL(&Mux);
        copy_text(name, Lists[list].name);
        portEXIT_CRITICAL(&Mux);
    }
}

uint8_t setlist_get_count_of(uint8_t list)
{
    return (list < ListCount) ? Lists[list].count : 0;
}

bool setlist_get_song_of(uint8_t list, uint8_t index, tSetlistSong* song)
{
    bool is_found = false;

    if (list < ListCount)
    {
        portENTER_CRITICAL(&Mux);
        is_found = index < Lists[list].count;
        if (is_found)
        {
            *song = Lists[list].songs[index];
        }
        portEXIT_CRITICAL(&Mux);
    }
    return is_found;
}

static bool has_same_presets(const tSetlist* list, const tSetlistSong* songs, uint8_t count)
{
    bool is_same = list->count == count;

    for (uint8_t index = 0; is_same && (index < count); index++)
    {
        is_same = list->songs[index].preset == songs[index].preset;
    }
    return is_same;
}

bool setlist_replace_list(uint8_t list, const char* name, const tSetlistSong* songs, uint8_t count)
{
    if ((list >= ListCount) || !are_songs_valid(songs, count))
    {
        return false;
    }

    portENTER_CRITICAL(&Mux);
    tSetlist* replaced = &Lists[list];
    bool is_same_show = has_same_presets(replaced, songs, count);
    memset((void*)replaced->songs, 0, sizeof(replaced->songs));
    if (count > 0)
    {
        memcpy((void*)replaced->songs, (const void*)songs, count * sizeof(tSetlistSong));
    }
    for (uint8_t index = 0; index < count; index++)
    {
        replaced->songs[index].title[SETLIST_TEXT_LENGTH - 1] = 0;
    }
    replaced->count = count;
    copy_text(replaced->name, name);
    if ((list == Selected) && !is_same_show)
    {
        rewind_list();
    }
    changed(list);
    portEXIT_CRITICAL(&Mux);
    return true;
}

uint8_t setlist_get_count(void)
{
    return Lists[Selected].count;
}

uint8_t setlist_get(uint8_t index)
{
    return (index < SETLIST_MAX) ? Lists[Selected].songs[index].preset : 0;
}

bool setlist_get_song(uint8_t index, tSetlistSong* song)
{
    return setlist_get_song_of(Selected, index, song);
}

bool setlist_set_song(uint8_t index, const tSetlistSong* song)
{
    bool is_set = false;

    if (is_song_valid(song))
    {
        portENTER_CRITICAL(&Mux);
        is_set = index < Lists[Selected].count;
        if (is_set)
        {
            Lists[Selected].songs[index] = *song;
            Lists[Selected].songs[index].title[SETLIST_TEXT_LENGTH - 1] = 0;
            changed(Selected);
        }
        portEXIT_CRITICAL(&Mux);
    }
    return is_set;
}

uint32_t setlist_get_version(void)
{
    return Version;
}

// the name stays
bool setlist_replace(const uint8_t* presets, uint8_t count)
{
    for (uint8_t index = 0; index < count; index++)
    {
        if ((count > SETLIST_MAX) || (presets[index] >= MAX_SUPPORTED_PRESETS))
        {
            return false;
        }
    }

    portENTER_CRITICAL(&Mux);
    tSetlist* list = &Lists[Selected];
    memset((void*)list->songs, 0, sizeof(list->songs));
    for (uint8_t index = 0; index < count; index++)
    {
        list->songs[index].preset = presets[index];
    }
    list->count = count;
    rewind_list();
    changed(Selected);
    portEXIT_CRITICAL(&Mux);
    return true;
}

bool setlist_add(uint8_t preset)
{
    bool is_added = false;

    portENTER_CRITICAL(&Mux);
    tSetlist* list = &Lists[Selected];
    if ((list->count < SETLIST_MAX) && (preset < MAX_SUPPORTED_PRESETS))
    {
        list->songs[list->count++] = (tSetlistSong){.preset = preset};
        changed(Selected);
        is_added = true;
    }
    portEXIT_CRITICAL(&Mux);
    return is_added;
}

void setlist_remove(uint8_t index)
{
    portENTER_CRITICAL(&Mux);
    tSetlist* list = &Lists[Selected];
    if (index < list->count)
    {
        list->count--;
        memmove((void*)&list->songs[index], (void*)&list->songs[index + 1], (list->count - index) * sizeof(tSetlistSong));

        // also if it is the current one: the one that takes its place comes next
        Position -= (index <= Position) ? 1 : 0;
        IsStarted = IsStarted && (list->count > 0);
        changed(Selected);
    }
    portEXIT_CRITICAL(&Mux);
}

void setlist_swap_with_next(uint8_t index)
{
    portENTER_CRITICAL(&Mux);
    tSetlist* list = &Lists[Selected];
    if (index + 1 < list->count)
    {
        tSetlistSong song = list->songs[index];
        list->songs[index] = list->songs[index + 1];
        list->songs[index + 1] = song;

        if (Position == index)
        {
            Position++;
        }
        else if (Position == index + 1)
        {
            Position--;
        }
        changed(Selected);
    }
    portEXIT_CRITICAL(&Mux);
}

bool setlist_start(uint8_t current_preset, uint8_t* preset)
{
    portENTER_CRITICAL(&Mux);
    IsStarted = Lists[Selected].count > 0;
    if (IsStarted && ((Position < 0) || (Position >= Lists[Selected].count) || (Lists[Selected].songs[Position].preset != current_preset)))
    {
        Position = 0;
        for (int index = 0; index < Lists[Selected].count; index++)
        {
            if (Lists[Selected].songs[index].preset == current_preset)
            {
                Position = index;
                break;
            }
        }
    }
    *preset = IsStarted ? Lists[Selected].songs[Position].preset : current_preset;
    bool is_started = IsStarted;
    portEXIT_CRITICAL(&Mux);
    return is_started;
}

void setlist_stop(void)
{
    IsStarted = false;
}

bool setlist_is_started(void)
{
    return IsStarted;
}

int setlist_get_position(void)
{
    return Position;
}

// -1 at the end
static int find_neighbour(bool is_forward, bool is_loop)
{
    int next = is_forward ? (Position + 1) : (Position - 1);

    if ((next >= 0) && (next < Lists[Selected].count))
    {
        return next;
    }
    if (!is_loop || (Lists[Selected].count == 0))
    {
        return -1;
    }
    return is_forward ? 0 : (Lists[Selected].count - 1);
}

static bool find_song(bool is_forward, bool is_loop, bool is_moving, tSetlistSong* song)
{
    portENTER_CRITICAL(&Mux);
    int next = find_neighbour(is_forward, is_loop);
    if (next >= 0)
    {
        *song = Lists[Selected].songs[next];
        Position = is_moving ? next : Position;
    }
    portEXIT_CRITICAL(&Mux);
    return next >= 0;
}

bool setlist_step(bool is_forward, bool is_loop, uint8_t* preset)
{
    tSetlistSong song;
    bool is_found = find_song(is_forward, is_loop, true, &song);

    if (is_found)
    {
        *preset = song.preset;
    }
    return is_found;
}

bool setlist_peek_next_song(bool is_loop, tSetlistSong* song)
{
    return find_song(true, is_loop, false, song);
}

bool setlist_peek_next(bool is_loop, uint8_t* preset)
{
    tSetlistSong song;
    bool is_found = setlist_peek_next_song(is_loop, &song);

    if (is_found)
    {
        *preset = song.preset;
    }
    return is_found;
}
