#include "display_skin_tabs.h"
#include "display_tool.h"
#include "skin_order.h"

const char* const SkinTabNames[SKIN_SECTIONS] = {"Clean", "Crunch", "High Gain", "Bass Amps", "Pedals"};

static lv_obj_t* tabs[SKIN_SECTIONS];
static void (*tab_chosen)(uint8_t section);

static void light(uint8_t section)
{
    for (uint8_t index = 0; index < SKIN_SECTIONS; index++)
    {
        display_tool_set_lit(tabs[index], index == section);
    }
}

static void tab_clicked(lv_event_t* e)
{
    for (uint8_t index = 0; index < SKIN_SECTIONS; index++)
    {
        if (tabs[index] == lv_event_get_current_target(e))
        {
            light(index);
            tab_chosen(index);
        }
    }
}

void display_skin_tabs_create(lv_obj_t* parent, lv_coord_t y, uint8_t section, void (*chosen)(uint8_t section))
{
    const lv_coord_t width = LV_HOR_RES / SKIN_SECTIONS;

    lv_obj_t* bar = display_create_bar(parent, y, SKIN_TABS_HEIGHT, true);
    tab_chosen = chosen;
    for (uint8_t index = 0; index < SKIN_SECTIONS; index++)
    {
        tabs[index] = display_create_tool(bar, "", SkinTabNames[index], index * width, width, SKIN_TABS_HEIGHT - 1, tab_clicked);
        if (index > 0)
        {
            display_tool_add_line(tabs[index]);
        }
    }
    light(section);
}
