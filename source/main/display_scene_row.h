#ifndef _DISPLAY_SCENE_ROW_H
#define _DISPLAY_SCENE_ROW_H

#include "lvgl.h"

#define SCENE_ROW_HEIGHT        106
#define SCENE_ROW_LOW_HEIGHT    60

typedef enum
{
    SCENE_ROW_EDIT,             // tap to use, hold to save
    SCENE_ROW_PICK,             // only to use, for the stage
    SCENE_ROW_SAVE              // a tap saves the current tone and closes the popup. Without the boost
} tSceneRowKind;

// Three scenes and the boost. The row follows the changes by itself
lv_obj_t* display_scene_row_create(lv_obj_t* parent, const lv_area_t* area, tSceneRowKind kind);

const char* display_scene_get_name(uint8_t scene);

#endif
