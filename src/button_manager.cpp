#include <Arduino.h>

#include "button_manager.h"
#include "debug_config.h"
#include "hardware_config.h"
#include "ui_config.h"

namespace buttonManager
{
namespace
{
bool rawPressed = false;
bool stablePressed = false;
bool waitingForSecondTap = false;
bool secondTapStarted = false;
bool brightnessMode = false;
uint32_t rawChangedAt = 0;
uint32_t pressedAt = 0;
uint32_t firstReleasedAt = 0;

static_assert(uiConfig::BUTTON_DEBOUNCE_MS < uiConfig::BUTTON_DOUBLE_CLICK_MS, "Invalid touch timing");
static_assert(uiConfig::BUTTON_DOUBLE_CLICK_MS < uiConfig::BUTTON_LONG_PRESS_MS, "Invalid hold timing");
static_assert(uiConfig::BUTTON_LONG_PRESS_MS < uiConfig::BUTTON_VERY_LONG_PRESS_MS, "Invalid hold timing");
}

void begin()
{
    pinMode(hardware::TouchButton, INPUT);
    rawPressed = digitalRead(hardware::TouchButton) == hardware::TouchActiveHigh;
    stablePressed = rawPressed;
    rawChangedAt = millis();
    pressedAt = rawChangedAt;
    waitingForSecondTap = false;
    secondTapStarted = false;
    brightnessMode = false;
#if DEBUG_BUTTON
    Serial.print("[BUTTON] Initialized: GP4, active ");
    Serial.print(hardware::TouchActiveHigh ? "HIGH" : "LOW");
    Serial.print(", idle=");
    Serial.println(digitalRead(hardware::TouchButton));
#endif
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

    if (rawPressed != stablePressed && now - rawChangedAt >= uiConfig::BUTTON_DEBOUNCE_MS)
    {
        stablePressed = rawPressed;
        if (stablePressed)
        {
            pressedAt = now;
            secondTapStarted = waitingForSecondTap &&
                               rawChangedAt - firstReleasedAt <= uiConfig::BUTTON_DOUBLE_CLICK_MS;
#if DEBUG_BUTTON
            Serial.println("[BUTTON] Pressed");
#endif
            if (waitingForSecondTap && !secondTapStarted)
            {
                waitingForSecondTap = false;
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Single click");
#endif
                return Gesture::SingleTap;
            }
        }
        else
        {
            const uint32_t duration = now - pressedAt;
#if DEBUG_BUTTON
            Serial.print("[BUTTON] Released, duration=");
            Serial.print(duration);
            Serial.println(" ms");
#endif
            if (brightnessMode)
            {
                if (duration < uiConfig::BUTTON_LONG_PRESS_MS)
                {
#if DEBUG_BUTTON
                    Serial.println("[BUTTON] Single click");
#endif
                    return Gesture::SingleTap;
                }
                return Gesture::None;
            }
            if (duration >= uiConfig::BUTTON_VERY_LONG_PRESS_MS)
            {
                waitingForSecondTap = false;
                secondTapStarted = false;
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Very long press");
#endif
                return Gesture::PinHold;
            }
            if (duration >= uiConfig::BUTTON_LONG_PRESS_MS)
            {
                waitingForSecondTap = false;
                secondTapStarted = false;
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Long press");
#endif
                return Gesture::BrightnessHold;
            }
            if (secondTapStarted)
            {
                waitingForSecondTap = false;
                secondTapStarted = false;
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Double click");
#endif
                return Gesture::DoubleTap;
            }
            waitingForSecondTap = true;
            secondTapStarted = false;
            firstReleasedAt = now;
        }
    }

    if (waitingForSecondTap && !rawPressed && !stablePressed &&
        now - firstReleasedAt > uiConfig::BUTTON_DOUBLE_CLICK_MS)
    {
        waitingForSecondTap = false;
#if DEBUG_BUTTON
        Serial.println("[BUTTON] Single click");
#endif
        return Gesture::SingleTap;
    }

    return Gesture::None;
}

void setBrightnessMode(bool enabled)
{
    brightnessMode = enabled;
    waitingForSecondTap = false;
    secondTapStarted = false;
}

bool isPressed()
{
    return rawPressed || stablePressed;
}
}
