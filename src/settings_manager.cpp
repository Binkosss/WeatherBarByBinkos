#include <Arduino.h>
#include <EEPROM.h>

#include "Configs/debug_config.h"
#include "settings_manager.h"
#include "gui.h"
#include "Configs/ui_config.h"

namespace settingsManager
{
namespace
{
constexpr uint8_t SETTINGS_MARKER = 0xB7;
constexpr uint8_t DEFAULT_VIEW_MARKER = 0xD6;
constexpr uint8_t EEPROM_BYTES = 6;
uint8_t savedBrightness = uiConfig::DEFAULT_BRIGHTNESS;
uint8_t savedDefaultView = 0;
bool defaultViewValid = false;

bool validBrightness(uint8_t brightness)
{
    for (uint8_t level : uiConfig::BRIGHTNESS_LEVELS)
    {
        if (level == brightness)
        {
            return true;
        }
    }
    return false;
}
}

uint8_t begin()
{
    EEPROM.begin(EEPROM_BYTES);
    const uint8_t brightness = EEPROM.read(1);
    if (EEPROM.read(0) == SETTINGS_MARKER &&
        EEPROM.read(2) == static_cast<uint8_t>(~brightness) &&
        validBrightness(brightness))
    {
        savedBrightness = brightness;
    }
    const uint8_t viewId = EEPROM.read(4);
    if (EEPROM.read(3) == DEFAULT_VIEW_MARKER &&
        EEPROM.read(5) == static_cast<uint8_t>(~viewId) &&
        gui::isScreenAvailable(viewId))
    {
        savedDefaultView = viewId;
        defaultViewValid = true;
    }
#if DEBUG_SETTINGS
    Serial.print("[SETTINGS] Brightness loaded: ");
    Serial.print(savedBrightness);
    Serial.println('%');
    Serial.print("[SETTINGS] Default view: ");
    Serial.println(savedDefaultView);
#endif
    return savedBrightness;
}

bool saveBrightness(uint8_t brightness)
{
    if (!validBrightness(brightness))
    {
#if DEBUG_ERRORS
        Serial.println("[SETTINGS] Invalid brightness");
#endif
        return false;
    }
    if (brightness == savedBrightness)
    {
        return true;
    }

    EEPROM.write(0, SETTINGS_MARKER);
    EEPROM.write(1, brightness);
    EEPROM.write(2, static_cast<uint8_t>(~brightness));
    if (EEPROM.read(0) != SETTINGS_MARKER ||
        EEPROM.read(1) != brightness ||
        EEPROM.read(2) != static_cast<uint8_t>(~brightness) ||
        !EEPROM.commit())
    {
#if DEBUG_ERRORS
        Serial.println("[SETTINGS] EEPROM save failed");
#endif
        return false;
    }
    savedBrightness = brightness;
#if DEBUG_SETTINGS
    Serial.println("[SETTINGS] Brightness saved to EEPROM");
#endif
    return true;
}

uint8_t defaultView()
{
    return savedDefaultView;
}

bool saveDefaultView(uint8_t viewId)
{
    if (!gui::isScreenAvailable(viewId))
    {
#if DEBUG_ERRORS
        Serial.println("[SETTINGS] Invalid default view");
#endif
        return false;
    }
    if (viewId == savedDefaultView && defaultViewValid)
    {
#if DEBUG_SETTINGS
        Serial.println("[SETTINGS] Default view unchanged; EEPROM write skipped");
#endif
        return true;
    }

    EEPROM.write(3, DEFAULT_VIEW_MARKER);
    EEPROM.write(4, viewId);
    EEPROM.write(5, static_cast<uint8_t>(~viewId));
    if (EEPROM.read(3) != DEFAULT_VIEW_MARKER ||
        EEPROM.read(4) != viewId ||
        EEPROM.read(5) != static_cast<uint8_t>(~viewId) ||
        !EEPROM.commit())
    {
#if DEBUG_ERRORS
        Serial.println("[SETTINGS] Default view save failed");
#endif
        return false;
    }
    savedDefaultView = viewId;
    defaultViewValid = true;
#if DEBUG_SETTINGS
    Serial.print("[SETTINGS] Default view saved: ");
    Serial.println(viewId);
#endif
    return true;
}
}
