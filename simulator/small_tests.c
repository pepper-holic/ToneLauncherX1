// Small modules: messages kept for a busy task, pages of other sites, the type of the cabinet, a boost that isn't sent
#include <stdio.h>
#include <string.h>
#include "cabinet_choice.h"
#include "control.h"
#include "kept_messages.h"
#include "nvs.h"
#include "solo_boost.h"
#include "tone_backup.h"
#include "tone_origin.h"
#include "tonex_params.h"
#include "web_origin.h"

#define ROOM    4

typedef struct
{
    int key;
    int value;
} tNote;

static int failures;

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static bool is_same_key(const void* first, const void* second)
{
    return ((const tNote*)first)->key == ((const tNote*)second)->key;
}

static void test_kept(void)
{
    tKeptMessages list = {0};
    tNote note;

    check(!kept_messages_add(&list, &(tNote){1, 1}) && !kept_messages_take(&list, &note), "a list without memory takes nothing");
    kept_messages_init(&list, sizeof(tNote), ROOM, is_same_key);
    check(!kept_messages_take(&list, &note), "nothing is kept at first");
    for (int key = 0; key < ROOM; key++)
    {
        kept_messages_add(&list, &(tNote){key, key * 10});
    }
    check(!kept_messages_add(&list, &(tNote){ROOM, 0}), "a full list refuses another message");
    check(kept_messages_add(&list, &(tNote){1, 99}), "but takes a newer value of one it has");
    kept_messages_forget(&list, &(tNote){2, 0});
    kept_messages_forget(&list, &(tNote){77, 0});
    bool is_right = kept_messages_take(&list, &note) && (note.key == 0) && (note.value == 0);
    is_right &= kept_messages_take(&list, &note) && (note.key == 1) && (note.value == 99);
    is_right &= kept_messages_take(&list, &note) && (note.key == 3) && (note.value == 30);
    check(is_right && !kept_messages_take(&list, &note), "they come back in their order, without the forgotten one");
}

static void test_origin(void)
{
    check(web_origin_is_allowed("http://192.168.4.1", "192.168.4.1") && web_origin_is_allowed("http://tonex.local", "tonex.local")
        && web_origin_is_allowed("http://10.0.0.5:8080", "10.0.0.5:8080"), "the page of the controller is allowed");
    check(web_origin_is_allowed(NULL, "192.168.4.1"), "and programs that aren't a browser");
    check(!web_origin_is_allowed("http://evil.example", "192.168.4.1") && !web_origin_is_allowed("https://192.168.4.1", "192.168.4.1")
        && !web_origin_is_allowed("http://192.168.4.1.evil.example", "192.168.4.1") && !web_origin_is_allowed("http://192.168.4.1", "192.168.4.10"),
        "pages of other sites are refused");
    check(!web_origin_is_allowed("null", "192.168.4.1") && !web_origin_is_allowed("", "192.168.4.1") && !web_origin_is_allowed("http://", "")
        && !web_origin_is_allowed("http://a", NULL), "also without a proper address");
}

// a tone as the pedal sends it, with this type of cabinet
static void read_original(uint16_t preset, const char* name, float type)
{
    static uint8_t data[16 + 5 * TONEX_PARAM_LAST];
    uint16_t length = 0;
    const uint8_t marker[] = {0xBA, 0x03, 0xBA, 0x6D};

    memcpy(data, marker, sizeof(marker));
    length = sizeof(marker);
    for (int index = 0; index < TONEX_PARAM_LAST; index++)
    {
        float value = (index == TONEX_PARAM_CABINET_TYPE) ? type : 0;
        data[length] = 0x88;
        memcpy(&data[length + 1], &value, sizeof(value));
        length += 5;
    }
    tone_origin_start(0);
    tone_backup_note_name(preset, name);
    tone_origin_receive(preset, name, data, length);
    tone_origin_finish();
}

static void test_cabinet(void)
{
    tone_origin_load();
    check((cabinet_choice_toggle(1, TONEX_CABINET_VIR) == TONEX_CABINET_DISABLED) && (cabinet_choice_toggle(1, TONEX_CABINET_DISABLED) == TONEX_CABINET_VIR),
        "a VIR cabinet comes back after off and on");
    check((cabinet_choice_toggle(1, TONEX_CABINET_TONE_MODEL) == TONEX_CABINET_DISABLED)
        && (cabinet_choice_toggle(1, TONEX_CABINET_DISABLED) == TONEX_CABINET_TONE_MODEL), "the one of the Tone Model too");
    cabinet_choice_toggle(1, TONEX_CABINET_VIR);
    check(cabinet_choice_toggle(2, TONEX_CABINET_DISABLED) == TONEX_CABINET_TONE_MODEL, "it isn't taken for another preset");
    check(cabinet_choice_toggle(1, TONEX_CABINET_DISABLED) == TONEX_CABINET_VIR, "and still there when the first one is back");
    check(cabinet_choice_toggle(1, TONEX_CABINET_DISABLED) == TONEX_CABINET_TONE_MODEL, "an old choice isn't used twice");

    read_original(6, "VIR", TONEX_CABINET_VIR);
    check(cabinet_choice_toggle(6, TONEX_CABINET_DISABLED) == TONEX_CABINET_VIR, "switched off elsewhere: the type of the first tone");
    read_original(7, "OFF", TONEX_CABINET_DISABLED);
    check(cabinet_choice_toggle(7, TONEX_CABINET_DISABLED) == TONEX_CABINET_TONE_MODEL, "a preset without a cabinet can still be switched on");
    check(cabinet_choice_toggle(500, TONEX_CABINET_DISABLED) == TONEX_CABINET_TONE_MODEL, "a preset that doesn't exist does no harm");
}

static void test_boost_failure(void)
{
    tModellerParameter* params;

    tonex_params_get_locked_access(&params);
    tonex_params_release_locked_access();
    float* volume = &params[TONEX_GLOBAL_MASTER_VOLUME].Value;
    params[TONEX_GLOBAL_MASTER_VOLUME].Max = 3;
    params[TONEX_GLOBAL_MASTER_VOLUME].Min = -40;
    solo_boost_set(false);
    solo_boost_pedal_connected();
    *volume = -10;

    solo_boost_set(true);
    *volume = -10;
    solo_boost_send_failed();
    check(!solo_boost_is_on(), "Boost is off if the volume didn't arrive");
    solo_boost_send_failed();
    check(!solo_boost_is_on(), "a failure of something else changes nothing");
    solo_boost_set(true);
    solo_boost_volume_received(-7);
    solo_boost_send_failed();
    check(solo_boost_is_on(), "once the pedal has confirmed it, it stays on");
    solo_boost_set(false);
    *volume = -7;
    solo_boost_send_failed();
    check(solo_boost_is_on(), "and on again if switching off didn't arrive");
    solo_boost_set(false);
    check(*volume == -10, "the old volume isn't lost by that");
    solo_boost_volume_received(-10);

    // the pedal is slow: the volume here follows later
    solo_boost_set(true);
    solo_boost_volume_received(-7);
    solo_boost_set(false);
    *volume = -7;
    solo_boost_set(true);
    check(*volume == -7, "off and on quickly doesn't add the boost twice");
    solo_boost_volume_received(-7);
    solo_boost_set(false);
    check(*volume == -10, "and off is the old volume");
    solo_boost_volume_received(-10);
}

int test_small_modules(void)
{
    failures = 0;
    test_kept();
    test_origin();
    test_cabinet();
    test_boost_failure();
    return failures;
}
