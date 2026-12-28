#include <stddef.h>
#include "midi_actions.h"

#define TOGGLE          64
#define BOOST_CONTROL   96
#define ON              127
#define BOOST_ACTION    3           // places in the list below
#define SCENE_ACTION    4
#define NEXT_ACTION     1
#define PREVIOUS_ACTION 2
#define BANK_DOWN       2           // controls of the Chocolate, with "Bank MIDI" switched on
#define BANK_UP         3
#define BANK_VALUE      5
#define NOTHING         0xFF

typedef struct
{
    uint8_t control;
    uint8_t value;
} tAction;

static const tAction Actions[] = {
    {NOTHING, 0},
    {87, 0},                    // next preset
    {86, 0},                    // previous preset
    {BOOST_CONTROL, 0},
    {97, 0},                    // scenes
    {97, 1},
    {97, 2},
    {12, TOGGLE},               // bypass
    {10, 0},                    // tap tempo
    {14, TOGGLE},               // gate
    {18, TOGGLE},               // comp
    {32, TOGGLE},               // mod
    {2, TOGGLE},                // delay
    {75, TOGGLE},               // reverb
};

#define ACTION_COUNT    ((int)(sizeof(Actions) / sizeof(Actions[0])))

bool midi_action_is_valid(int number)
{
    return (number >= MIDI_ACTION_FIRST) && (number < MIDI_ACTION_FIRST + ACTION_COUNT);
}

uint8_t midi_action_on_stage(uint8_t program, uint8_t target)
{
    static const uint8_t Buttons[] = {SCENE_ACTION, SCENE_ACTION + 1, SCENE_ACTION + 2, BOOST_ACTION};

    return midi_action_is_valid(target) ? target : MIDI_ACTION_FIRST + Buttons[program % sizeof(Buttons)];
}

uint8_t midi_action_of_bank_change(uint8_t control, uint8_t value)
{
    if ((value != BANK_VALUE) || ((control != BANK_DOWN) && (control != BANK_UP)))
    {
        return 0;
    }
    return MIDI_ACTION_FIRST + ((control == BANK_UP) ? NEXT_ACTION : PREVIOUS_ACTION);
}

bool midi_action_get(uint8_t number, bool is_boost_on, uint8_t* control, uint8_t* value)
{
    if (!midi_action_is_valid(number) || (Actions[number - MIDI_ACTION_FIRST].control == NOTHING))
    {
        return false;
    }
    *control = Actions[number - MIDI_ACTION_FIRST].control;
    *value = Actions[number - MIDI_ACTION_FIRST].value;
    if (*control == BOOST_CONTROL)
    {
        *value = is_boost_on ? 0 : ON;
    }
    return true;
}
