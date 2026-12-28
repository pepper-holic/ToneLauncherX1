// mirrors the LVGL options in source/sdkconfig.defaults that affect the UI
#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

#define LV_COLOR_DEPTH              16
#define LV_COLOR_16_SWAP            0
#define LV_MEM_CUSTOM               1
#define LV_TICK_CUSTOM              1
#define LV_TICK_CUSTOM_INCLUDE      "sim_tick.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (sim_tick_ms())
#define LV_THEME_DEFAULT_GROW       0
#define LV_THEME_DEFAULT_TRANSITION_TIME 5
#define LV_USE_LOG                  1
#define LV_LOG_LEVEL                LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF               1

#define LV_FONT_MONTSERRAT_14       1
#define LV_FONT_MONTSERRAT_20       1
#define LV_FONT_MONTSERRAT_24       1
#define LV_FONT_MONTSERRAT_34       1

#endif
