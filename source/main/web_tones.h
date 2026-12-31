#pragma once

#include <stdbool.h>
#include "json_parser.h"
#include "json_generator.h"

// The backup of the tones and the scenes, one preset at a time, so that the web page can put them into a file and back.
// The tones from a file become the backup of the controller. They get into the pedal with "Restore" on the LCD
void web_tones_build_state_json(json_gen_str_t* json);          // "COUNT" goes up when a backup is complete
bool web_tones_build_json(json_gen_str_t* json, jparse_ctx_t* request);
bool web_tones_apply(jparse_ctx_t* json);                       // not stored until control_request_save_tone_file()
void web_tones_build_reply_json(json_gen_str_t* json, const char* command, bool is_good);
