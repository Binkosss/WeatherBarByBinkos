#pragma once

#include <Arduino_GFX_Library.h>
#include "button_manager.h"
#include "Configs/debug_config.h"

namespace gui
{
// Wartości zapisane w EEPROM są niezależne od kolejności nawigacji.
enum class ScreenId : uint8_t
{
    Home = 0,
    Hourly = 1,
    Temperature = 2,
    Precipitation = 3,
    Clouds = 4,
    Daily = 5,
    Wind = 6,
    Details = 7
};

bool isScreenAvailable(uint8_t viewId);
#ifndef ARDUINO
bool selectPreviewScreen(const char *name);
#endif
void begin(Arduino_GFX &display);
void setBrightnessPercent(uint8_t percent);
void setDefaultView(uint8_t viewId);
uint8_t defaultView();
void showDefaultViewSaved();
bool handleGesture(buttonManager::Gesture gesture);
bool update(bool wifiConnected, bool timeSynchronized);
uint8_t brightnessPercent();
#if DEBUG_ICONS
void handleIconTestGesture(buttonManager::Gesture gesture);
void updateIconTest();
#endif
}
