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
bool brightnessMode = false;
uint32_t rawChangedAt = 0;
uint32_t pressedAt = 0;
uint32_t lastPollAt = 0;
uint32_t maximumPollGap = 0;

static_assert(uiConfig::BUTTON_DEBOUNCE_MS < uiConfig::BUTTON_LONG_PRESS_MS, "Invalid touch timing");
static_assert(uiConfig::BUTTON_LONG_PRESS_MS <= uiConfig::BUTTON_BRIGHTNESS_MAX_MS, "Invalid hold timing");
static_assert(uiConfig::BUTTON_BRIGHTNESS_MAX_MS < uiConfig::BUTTON_DEFAULT_SCREEN_MS, "Invalid hold timing");
}

void begin()
{
    pinMode(hardware::TouchButton, INPUT);
    rawPressed = digitalRead(hardware::TouchButton) == hardware::TouchActiveHigh;
    stablePressed = rawPressed;
    rawChangedAt = millis();
    pressedAt = rawChangedAt;
    lastPollAt = rawChangedAt;
    maximumPollGap = 0;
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
    const uint32_t pollGap = now - lastPollAt;
    lastPollAt = now;
    if (pollGap > maximumPollGap)
    {
        maximumPollGap = pollGap;
    }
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
            // Czas mierzymy od pierwszej zaobserwowanej zmiany, przed debounce.
            pressedAt = rawChangedAt;
            maximumPollGap = 0;
#if DEBUG_BUTTON
            Serial.println("[BUTTON] Pressed");
#endif
        }
        else
        {
            const uint32_t duration = rawChangedAt - pressedAt;
#if DEBUG_BUTTON
            Serial.print("[BUTTON] Released, duration=");
            Serial.print(duration);
            Serial.println(" ms");
            Serial.print("[BUTTON] Maximum sampling gap during hold: ");
            Serial.print(maximumPollGap);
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
#if DEBUG_ICONS
            if (duration >= uiConfig::BUTTON_LONG_PRESS_MS)
            {
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Icon test pause/resume");
#endif
                return Gesture::BrightnessHold;
            }
#if DEBUG_BUTTON
            Serial.println("[BUTTON] Icon test next");
#endif
            return Gesture::SingleTap;
#else
            if (duration >= uiConfig::BUTTON_DEFAULT_SCREEN_MS)
            {
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Default screen hold");
#endif
                return Gesture::SetDefaultHold;
            }
            if (duration >= uiConfig::BUTTON_LONG_PRESS_MS &&
                duration <= uiConfig::BUTTON_BRIGHTNESS_MAX_MS)
            {
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Long press");
#endif
                return Gesture::BrightnessHold;
            }
            if (duration < uiConfig::BUTTON_LONG_PRESS_MS)
            {
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Single click");
#endif
                return Gesture::SingleTap;
            }
#endif
        }
    }

    return Gesture::None;
}

void setBrightnessMode(bool enabled)
{
    brightnessMode = enabled;
}

bool isPressed()
{
    return rawPressed || stablePressed;
}
}
