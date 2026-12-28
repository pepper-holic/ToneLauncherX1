#ifndef _DISPLAY_TONE_SYNC_H
#define _DISPLAY_TONE_SYNC_H

// asks which tone to use when a preset was changed without the controller, see tone_sync.h
void display_tone_sync_init(void);

// what to do then: ask or always use one of them
void display_tone_sync_open_setting(void);

#endif
