// Loading again must give back the memory of the first time
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "control.h"
#include "usb_comms.h"
#include "tone_backup.h"
#include "tone_memory.h"
#include "tone_scenes.h"
#include "tone_origin.h"
#include "esp_heap_caps.h"
#include "control_stubs.h"

#define RELOADS     50

static void check_reloads(void (*load)(void), const char* name)
{
    load();
    int blocks = fake_heap_blocks;

    for (int count = 0; count < RELOADS; count++)
    {
        load();
    }
    check(fake_heap_blocks == blocks, name);
}

void test_memory(void)
{
    start_fresh();
    check_reloads(tone_backup_load, "loading the backups again loses no memory");
    check_reloads(tone_memory_load, "loading the remembered tones again loses no memory");
    check_reloads(tone_origin_load, "loading the original tones again loses no memory");
    check_reloads(tone_scenes_load, "loading the scenes again loses no memory");
}
