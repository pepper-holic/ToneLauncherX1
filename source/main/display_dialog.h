#ifndef _DISPLAY_DIALOG_H
#define _DISPLAY_DIALOG_H

#include "lvgl.h"

#define DIALOG_WIDTH            560
#define DIALOG_PADDING          28
#define DIALOG_BUTTON_HEIGHT    60
#define DIALOG_ROW_HEIGHT       72

typedef enum
{
    CONFIRM_NORMAL,
    CONFIRM_DANGER              // red, for what can't be undone
} tConfirmKind;

// asks first, then calls on_confirm. All text is English, and shown in Korean if there is a translation
void display_confirm(const char* title, const char* text, const char* confirm_text, tConfirmKind kind, void (*on_confirm)(void));

// Empty popup in the middle, with its content in a column. NULL if one is open already
lv_obj_t* display_dialog_create(void);
void display_dialog_add_text(lv_obj_t* dialog, const char* title, const char* text);
void display_dialog_close(void);
// false if a footswitch has selected another preset since then, with a message. For what changes the tone
bool display_dialog_check_preset(void);
bool display_check_preset(uint32_t preset);
// closes the popup, for LV_EVENT_CLICKED
void display_dialog_close_clicked(lv_event_t* e);

// short message at the top, that goes away by itself and doesn't block touches. The text is shown as it is. Returns the label
lv_obj_t* display_toast(const char* text);

// a choice over the whole width, with its text at the left
lv_obj_t* display_dialog_add_row(lv_obj_t* dialog, const char* text, uint32_t color, lv_event_cb_t callback);

// a button that only closes, at the lower edge of the box
void display_dialog_style_quiet(lv_obj_t* button);

#endif
