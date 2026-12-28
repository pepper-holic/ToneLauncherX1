#ifndef _SETLIST_H
#define _SETLIST_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

// The presets of a show in the order they are played, the same one can be in it several times.
// While it is started, next and previous go through it. Thread safe
#define SETLIST_MAX             30

void setlist_load(void);

// writes to flash. Call control_request_save_setlist() instead, from other tasks
esp_err_t setlist_save(void);
esp_err_t setlist_clear(void);

uint8_t setlist_get_count(void);
uint8_t setlist_get(uint8_t index);
bool setlist_add(uint8_t preset);               // false if it is full
void setlist_remove(uint8_t index);
void setlist_swap_with_next(uint8_t index);
bool setlist_replace(const uint8_t* presets, uint8_t count);

// goes on at the current preset if it is in the list. Otherwise at the first one: "preset" has to be selected then.
// false if the list is empty
bool setlist_start(uint8_t current_preset, uint8_t* preset);
void setlist_stop(void);
bool setlist_is_started(void);
int setlist_get_position(void);                 // -1 if the first one comes next

// false at the end of the list
bool setlist_step(bool is_forward, bool is_loop, uint8_t* preset);
bool setlist_peek_next(bool is_loop, uint8_t* preset);

#endif
