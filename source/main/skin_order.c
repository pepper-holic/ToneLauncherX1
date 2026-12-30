#include <stdint.h>
#include "control.h"
#include "skin_order.h"

// From clean to heavy, the same maker side by side. A line is a row on the screen
const uint8_t SkinOrder[] =
{
    // clean
    AMP_SKIN_FENDERTWIN, AMP_SKIN_SILVERFACE, AMP_SKIN_JBFENDERTWIN, AMP_SKIN_FENDERHOTROD,
    AMP_SKIN_FENDERTWEEDBIG, AMP_SKIN_FENDERTWEEDSMALL, AMP_SKIN_BASSMAN53, AMP_SKIN_MILKMAN,
    AMP_SKIN_ROLANDJAZZ, AMP_SKIN_AC30, AMP_SKIN_AC30COPPER, AMP_SKIN_TWOROCK,
    AMP_SKIN_JBDUMBLE1, AMP_SKIN_DUMBLE, AMP_SKIN_JBDUMBLE2, AMP_SKIN_JBDUMBLE3,
    AMP_SKIN_MATCHLESS, AMP_SKIN_ELEGANTBLUE,

    // crunch
    AMP_SKIN_SUPRO, AMP_SKIN_WOODAMP,
    AMP_SKIN_JCM, AMP_SKIN_JTM, AMP_SKIN_MODERNBLACKPLEXI, AMP_SKIN_MODERNWHITEPLEXI,
    AMP_SKIN_SILVERJUBILEE, AMP_SKIN_MARSHALLRED, AMP_SKIN_JBMARSHALLMK4, AMP_SKIN_HIWATT,
    AMP_SKIN_ORANGEOR120, AMP_SKIN_LANEY, AMP_SKIN_BLACKSTAR, AMP_SKIN_VICTORY,

    // high gain
    AMP_SKIN_MESABOOGIEDUAL, AMP_SKIN_MESAMARKV, AMP_SKIN_MESAMARKWOOD, AMP_SKIN_LONESTAR,
    AMP_SKIN_5150, AMP_SKIN_EVH, AMP_SKIN_FRIEDMANN, AMP_SKIN_SOLDANO,
    AMP_SKIN_JETCITY, AMP_SKIN_BOGNER, AMP_SKIN_ENGL, AMP_SKIN_ENGLPOWERBALL,
    AMP_SKIN_DIEZEL, AMP_SKIN_HUGHES, AMP_SKIN_PRS, AMP_SKIN_RANDALL,
    AMP_SKIN_REVV, AMP_SKIN_MEZZABARBA, AMP_SKIN_WHITEMODERN,

    // bass, then the ones for everything else
    AMP_SKIN_AMPEGCHROME, AMP_SKIN_AMPEGVR, AMP_SKIN_AMPEGCL, AMP_SKIN_AMPEGPRO,
    AMP_SKIN_AMPEGB15, AMP_SKIN_GALLIEN, AMP_SKIN_AGUILAR, AMP_SKIN_DARKGLASS,
    AMP_SKIN_MARKBASS, AMP_SKIN_ORANGEBASS, AMP_SKIN_FENDERBASS, AMP_SKIN_HARTKE,
    AMP_SKIN_SWR, AMP_SKIN_ASHDOWN, AMP_SKIN_MESASUBWAY, AMP_SKIN_ACOUSTIC,
    AMP_SKIN_TRACE, AMP_SKIN_SUNN, AMP_SKIN_BA500, AMP_SKIN_RACK,
    AMP_SKIN_TONEXAMPBLACK,

    // pedals, from overdrive to fuzz
    PEDAL_SKIN_IBANEZGREEN, PEDAL_SKIN_IBANEZDARKBLUE, PEDAL_SKIN_KLONGOLD, PEDAL_SKIN_KLONSILVER,
    PEDAL_SKIN_MORNINGGLORY, PEDAL_SKIN_MXRSINGLEGOLD, PEDAL_SKIN_MXRSINGLEORANGE, PEDAL_SKIN_MXRSINGLERED,
    PEDAL_SKIN_MXRDOUBLEBLACK, PEDAL_SKIN_BOSSYELLOW, PEDAL_SKIN_RATYELLOW, PEDAL_SKIN_FUZZRED,
    PEDAL_SKIN_BIGMUFF, PEDAL_SKIN_BIGMUFFBASS, PEDAL_SKIN_TONEXPEDAL,
};

const uint32_t SkinOrderCount = sizeof(SkinOrder) / sizeof(SkinOrder[0]);

// the first one of each section. build_skins.py reads this too
static const uint8_t SkinSectionFirst[SKIN_SECTIONS] =
{
    AMP_SKIN_FENDERTWIN, AMP_SKIN_SUPRO, AMP_SKIN_MESABOOGIEDUAL, AMP_SKIN_AMPEGCHROME, PEDAL_SKIN_IBANEZGREEN
};

uint32_t skin_section_start(uint32_t section)
{
    uint32_t position = 0;

    while ((position < SkinOrderCount) && ((section >= SKIN_SECTIONS) || (SkinOrder[position] != SkinSectionFirst[section])))
    {
        position++;
    }
    return position;
}

uint32_t skin_section_of(uint32_t position)
{
    uint32_t section = SKIN_SECTIONS - 1;

    while ((section > 0) && (position < skin_section_start(section)))
    {
        section--;
    }
    return section;
}

uint32_t skin_section_first_row(uint32_t section)
{
    uint32_t rows = 0;

    for (uint32_t index = 0; index < section; index++)
    {
        rows += (skin_section_start(index + 1) - skin_section_start(index) + SKIN_COLUMNS - 1) / SKIN_COLUMNS;
    }
    return rows;
}
