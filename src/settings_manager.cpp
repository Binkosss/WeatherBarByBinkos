#include <Arduino.h>
#include <EEPROM.h>

#include "debug_config.h"
#include "settings_manager.h"
#include "ui_config.h"

namespace settingsManager
{
namespace
{
constexpr uint8_t SETTINGS_MARKER = 0xB7;
constexpr uint8_t EEPROM_BYTES = 3;
uint8_t savedBrightness = uiConfig::DEFAULT_BRIGHTNESS;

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
#if DEBUG_SETTINGS
    Serial.print("[SETTINGS] Brightness loaded: ");
    Serial.print(savedBrightness);
    Serial.println('%');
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
}
