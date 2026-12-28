#ifndef _DISPLAY_MIC_ICON_H
#define _DISPLAY_MIC_ICON_H

#include <stdint.h>
#include "lvgl.h"

typedef struct
{
    lv_obj_t* obj;
    uint32_t color;
    uint8_t number;
    uint8_t type;                           // of the parameter: condenser, dynamic, ribbon
    float x;
    float z;
    lv_point_t badge;                       // in the parent, on the body of the microphone
} tMicIcon;

// Microphone with its capsule on the grid. The dot on it is the exact place
void display_mic_icon_create(lv_obj_t* parent, tMicIcon* icon);

// call it after a change of the position or the type
void display_mic_icon_update(tMicIcon* icon);

#endif
