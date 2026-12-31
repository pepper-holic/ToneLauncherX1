#pragma once

#include <stdbool.h>
#include "json_parser.h"
#include "json_generator.h"

// All setlists for the web page: names, and the songs with their titles, scenes and tempos
void web_setlists_build_json(json_gen_str_t* json);
bool web_setlists_apply(jparse_ctx_t* json);        // one of them. false if something in it is wrong, then it stays as it is
