#pragma once

#include <stdint.h>

namespace uiConfig
{
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;
constexpr uint32_t BUTTON_LONG_PRESS_MS = 1000;
constexpr uint32_t BUTTON_BRIGHTNESS_MAX_MS = 3000;
constexpr uint32_t BUTTON_DEFAULT_SCREEN_MS = 5000;
constexpr uint32_t BRIGHTNESS_TIMEOUT_MS = 10000;
constexpr uint32_t HOME_TIMEOUT_MS = 60000;
constexpr uint32_t DEFAULT_SCREEN_MESSAGE_MS = 2000;
constexpr uint8_t VIEW_COUNT = 1;
constexpr uint8_t BRIGHTNESS_LEVELS[] = {10, 25, 50, 75, 100};
constexpr uint8_t DEFAULT_BRIGHTNESS = 75;
}
