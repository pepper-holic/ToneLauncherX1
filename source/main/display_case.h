#ifndef _DISPLAY_CASE_H
#define _DISPLAY_CASE_H

#include "lvgl.h"
#include "display_skin.h"

// the empty front of an amplifier or a pedal, everything else is put on it
void display_case_create_amplifier(lv_obj_t* tab, tFinish finish);
void display_case_create_pedal(lv_obj_t* tab, tFinish finish);

#endif
