#pragma once
#include "sdkconfig.h"

#if CONFIG_BOARD_WS349
#define DISPLAY_BOARD_NAME "Waveshare 3.49"
#elif CONFIG_BOARD_WS35B
#define DISPLAY_BOARD_NAME "Waveshare 3.5B"
#elif CONFIG_BOARD_JC3248W535
#define DISPLAY_BOARD_NAME "JC3248W535"
#else
#define DISPLAY_BOARD_NAME "Waveshare 4.3B"
#endif
