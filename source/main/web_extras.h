#ifndef _WEB_EXTRAS_H
#define _WEB_EXTRAS_H

#include <stdbool.h>
#include "json_parser.h"
#include "json_generator.h"

// PC map, and skins, descriptions and favourites of the presets, for the backup and restore of the web page
void web_extras_build_json(json_gen_str_t* json);
// the PC map in the array that is open: presets or the actions of midi_actions.h
bool web_extras_read_pc_map(jparse_ctx_t* json, uint8_t* map, int preset_limit);
void web_extras_build_events_json(json_gen_str_t* json);

bool web_extras_apply(jparse_ctx_t* json);

// the note of one preset
bool web_extras_set_note(jparse_ctx_t* json);

#endif
