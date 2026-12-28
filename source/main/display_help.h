#ifndef _DISPLAY_HELP_H
#define _DISPLAY_HELP_H

// the pages of the settings are in the order of the tabs
typedef enum
{
    HELP_MAIN,
    HELP_LIST,
    HELP_SETLIST,
    HELP_MICS,
    HELP_EQ_GRAPH,
    HELP_GATE_GRAPH,
    HELP_COMP_GRAPH,
    HELP_DELAY_GRAPH,
    HELP_REVERB_GRAPH,
    HELP_FIRST_TAB,
    HELP_GATE = HELP_FIRST_TAB,
    HELP_COMP,
    HELP_AMP,
    HELP_EQ,
    HELP_MOD,
    HELP_DELAY,
    HELP_REVERB,
    HELP_GLOBAL,
    HELP_COUNT
} tHelpId;

// short manual of one screen, in a popup
void display_help_open(tHelpId id);

// name, version and licenses
void display_about_open(void);

#endif
