#include <Arduino.h>

#include "button_manager.h"
#include "Configs/debug_config.h"
#include "Configs/hardware_config.h"
#include "Configs/ui_config.h"

namespace buttonManager
{
namespace
{
bool rawPressed = false;
bool stablePressed = false;
bool brightnessMode = false;
bool defaultHoldHandled = false;
uint32_t rawChangedAt = 0;
uint32_t pressedAt = 0;
uint32_t lastPollAt = 0;
uint32_t maximumPollGap = 0;

static_assert(uiConfig::BUTTON_DEBOUNCE_MS < uiConfig::BUTTON_LONG_PRESS_MS, "Invalid touch timing");
static_assert(uiConfig::BUTTON_LONG_PRESS_MS < uiConfig::BUTTON_DEFAULT_SCREEN_MS, "Invalid hold timing");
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
    defaultHoldHandled = false;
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
        if (rawPressed)
        {
            maximumPollGap = 0;
        }
#if DEBUG_BUTTON
        Serial.print("[BUTTON] Raw ");
        if (rawPressed)
        {
            Serial.print("pressed");
        }
        else
        {
            Serial.print("released");
        }
        Serial.print(" at ");
        Serial.print(rawChangedAt);
        Serial.println(" ms");
#endif
    }

    if (rawPressed != stablePressed && now - rawChangedAt >= uiConfig::BUTTON_DEBOUNCE_MS)
    {
        stablePressed = rawPressed;
        if (stablePressed)
        {
            // Czas mierzymy od pierwszej zaobserwowanej zmiany, przed debounce.
            pressedAt = rawChangedAt;
            defaultHoldHandled = false;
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
            if (defaultHoldHandled)
            {
#if DEBUG_BUTTON
                Serial.println("[BUTTON] Release ignored after default screen event");
#endif
                return Gesture::None;
            }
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
            if (duration >= uiConfig::BUTTON_DEFAULT_SCREEN_MS)
            {
#if DEBUG_BUTTON
                Serial.print("[BUTTON] Default threshold reached on release: ");
                Serial.print(duration);
                Serial.println(" ms");
#endif
                defaultHoldHandled = true;
                return Gesture::SetDefaultHold;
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
            if (duration >= uiConfig::BUTTON_LONG_PRESS_MS)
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

    if (rawPressed && stablePressed && !brightnessMode && !defaultHoldHandled &&
        now - pressedAt >= uiConfig::BUTTON_DEFAULT_SCREEN_MS)
    {
        defaultHoldHandled = true;
#if DEBUG_BUTTON
        Serial.print("[BUTTON] Default threshold reached: ");
        Serial.print(now - pressedAt);
        Serial.println(" ms");
#endif
        return Gesture::SetDefaultHold;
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
