#ifndef _DISPLAY_HELP_PAGES_H
#define _DISPLAY_HELP_PAGES_H

#include "display_help.h"

#define HELP_MAX_LINES          8

typedef struct
{
    const char* name;
    const char* text;
} tHelpLine;

typedef struct
{
    const char* title;
    tHelpLine lines[HELP_MAX_LINES];
} tHelpPage;

extern const tHelpPage HelpPagesKorean[HELP_COUNT];
extern const tHelpPage HelpPagesEnglish[HELP_COUNT];

#endif
