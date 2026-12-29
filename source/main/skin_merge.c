#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "control.h"
#include "skin_merge.h"

typedef struct
{
    uint8_t from;
    uint8_t to;
} tPair;

// the same as MERGED in build_skins.py
static const tPair Merged[] =
{
    {AMP_SKIN_SILVERFACE, AMP_SKIN_FENDERTWIN},
    {AMP_SKIN_FENDERHOTROD, AMP_SKIN_FENDERTWIN},
    {AMP_SKIN_MODERNWHITEPLEXI, AMP_SKIN_JCM},
    {AMP_SKIN_MODERNBLACKPLEXI, AMP_SKIN_JCM},
    {AMP_SKIN_JTM, AMP_SKIN_JCM},
    {AMP_SKIN_MESAMARKWOOD, AMP_SKIN_MESAMARKV},
    {AMP_SKIN_LONESTAR, AMP_SKIN_MESAMARKV},
    {AMP_SKIN_JETCITY, AMP_SKIN_SOLDANO},
    {AMP_SKIN_TONEXAMPRED, AMP_SKIN_TONEXAMPBLACK},
    {AMP_SKIN_REVV, AMP_SKIN_TONEXAMPBLACK},
    {AMP_SKIN_HUGHES, AMP_SKIN_TONEXAMPBLACK},
    {PEDAL_SKIN_BOSSBLACK, PEDAL_SKIN_BOSSYELLOW},
    {PEDAL_SKIN_BOSSSILVER, PEDAL_SKIN_BOSSYELLOW},
    {PEDAL_SKIN_FUZZSILVER, PEDAL_SKIN_FUZZRED},
    {PEDAL_SKIN_LIFEPEDAL, PEDAL_SKIN_TONEXPEDAL},
    {PEDAL_SKIN_IBANEZBLUE, PEDAL_SKIN_IBANEZGREEN},
    {PEDAL_SKIN_IBANEZDARKBLUE, PEDAL_SKIN_IBANEZGREEN},
    {PEDAL_SKIN_IBANEZRED, PEDAL_SKIN_IBANEZGREEN},
    {PEDAL_SKIN_MXRDOUBLEBLACK, PEDAL_SKIN_MXRSINGLEORANGE},
    {PEDAL_SKIN_MXRDOUBLERED, PEDAL_SKIN_MXRSINGLEORANGE},
    {PEDAL_SKIN_MXRSINGLEBLACK, PEDAL_SKIN_MXRSINGLEORANGE},
    {PEDAL_SKIN_MXRSINGLEGOLD, PEDAL_SKIN_MXRSINGLEORANGE},
    {PEDAL_SKIN_MXRSINGLEGREEN, PEDAL_SKIN_MXRSINGLEORANGE},
    {PEDAL_SKIN_MXRSINGLEWHITE, PEDAL_SKIN_MXRSINGLEORANGE},
    {PEDAL_SKIN_MXRSINGLEYELLOW, PEDAL_SKIN_MXRSINGLEORANGE},
};

static const tPair Older[] =
{
    {AMP_SKIN_BLACKSTAR, AMP_SKIN_JCM},
    {AMP_SKIN_MATCHLESS, AMP_SKIN_ELEGANTBLUE},
    {AMP_SKIN_TWOROCK, AMP_SKIN_JBDUMBLE1},
    {AMP_SKIN_RACK, AMP_SKIN_TONEXAMPBLACK},
    {AMP_SKIN_DARKGLASS, AMP_SKIN_BA500},
    {AMP_SKIN_AGUILAR, AMP_SKIN_BA500},
    {AMP_SKIN_GALLIEN, AMP_SKIN_BA500},
    {PEDAL_SKIN_TONEXPEDAL, PEDAL_SKIN_MXRSINGLEORANGE},
};

static uint8_t find(const tPair* pairs, size_t count, uint8_t skin)
{
    for (size_t index = 0; index < count; index++)
    {
        if (pairs[index].from == skin)
        {
            return pairs[index].to;
        }
    }
    return skin;
}

uint8_t skin_get_merged(uint8_t skin)
{
    return find(Merged, sizeof(Merged) / sizeof(Merged[0]), skin);
}

bool skin_is_merged(uint8_t skin)
{
    return skin_get_merged(skin) != skin;
}

uint8_t skin_get_older(uint8_t skin)
{
    return find(Older, sizeof(Older) / sizeof(Older[0]), skin);
}
