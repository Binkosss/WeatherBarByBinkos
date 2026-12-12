#include <Arduino.h>

#include "button_manager.h"
#include "hardware_config.h"
#include "ui_config.h"

namespace buttonManager
{
namespace
{
bool rawPressed = false;
bool stablePressed = false;
bool waitingForSecondTap = false;
uint32_t rawChangedAt = 0;
uint32_t pressedAt = 0;
uint32_t firstReleasedAt = 0;

static_assert(uiConfig::DEBOUNCE_MS < uiConfig::DOUBLE_TAP_MS, "Invalid touch timing");
static_assert(uiConfig::PIN_HOLD_MS < uiConfig::BRIGHTNESS_HOLD_MS, "Invalid hold timing");
}

void begin()
{
    pinMode(hardware::TouchButton, INPUT);
    rawPressed = digitalRead(hardware::TouchButton) == hardware::TouchActiveHigh;
    stablePressed = rawPressed;
    rawChangedAt = millis();
    pressedAt = rawChangedAt;
}

Gesture update()
{
    const uint32_t now = millis();
    const bool currentRawPressed = digitalRead(hardware::TouchButton) == hardware::TouchActiveHigh;

    if (currentRawPressed != rawPressed)
    {
        rawPressed = currentRawPressed;
        rawChangedAt = now;
    }

    if (rawPressed != stablePressed && now - rawChangedAt >= uiConfig::DEBOUNCE_MS)
    {
        stablePressed = rawPressed;
        if (stablePressed)
        {
            pressedAt = now;
        }
        else
        {
            const uint32_t heldFor = now - pressedAt;
            if (heldFor >= uiConfig::BRIGHTNESS_HOLD_MS)
            {
                waitingForSecondTap = false;
                return Gesture::BrightnessHold;
            }
            if (heldFor >= uiConfig::PIN_HOLD_MS)
            {
                waitingForSecondTap = false;
                return Gesture::PinHold;
            }
            if (waitingForSecondTap && now - firstReleasedAt <= uiConfig::DOUBLE_TAP_MS)
            {
                waitingForSecondTap = false;
                return Gesture::DoubleTap;
            }
            waitingForSecondTap = true;
            firstReleasedAt = now;
        }
    }

    if (waitingForSecondTap && now - firstReleasedAt > uiConfig::DOUBLE_TAP_MS)
    {
        waitingForSecondTap = false;
        return Gesture::SingleTap;
    }

    return Gesture::None;
}
}
