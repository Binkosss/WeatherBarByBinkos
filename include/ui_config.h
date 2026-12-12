#pragma once

#include <stdint.h>

namespace uiConfig
{
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;
constexpr uint32_t BUTTON_DOUBLE_CLICK_MS = 300;
constexpr uint32_t BUTTON_LONG_PRESS_MS = 1000;
constexpr uint32_t BUTTON_VERY_LONG_PRESS_MS = 3000;
constexpr uint32_t BRIGHTNESS_TIMEOUT_MS = 10000;
constexpr uint32_t HOME_TIMEOUT_MS = 60000;
constexpr uint8_t BRIGHTNESS_LEVELS[] = {10, 25, 50, 75, 100};
constexpr uint8_t DEFAULT_BRIGHTNESS = 75;
}
