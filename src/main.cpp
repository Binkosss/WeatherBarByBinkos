#include <Arduino.h>
#include <Arduino_GFX_Library.h>

#include "button_manager.h"
#include "gui.h"
#include "hardware_config.h"
#include "time_manager.h"
#include "weather_manager.h"
#include "wifi_manager.h"

Arduino_RPiPicoSPI bus(hardware::Dc, hardware::Cs, hardware::Sck,
                       hardware::Mosi, hardware::UnusedMiso, spi0);
Arduino_ST7789 display(&bus, hardware::Reset, hardware::Rotation, true,
                       hardware::NativeWidth, hardware::NativeHeight,
                       hardware::ColumnOffset, hardware::RowOffset,
                       hardware::ColumnOffset, hardware::RowOffset);

bool displayReady = false;

void setBrightness(uint8_t percent)
{
    const uint8_t duty = (static_cast<uint16_t>(percent) * 255) / 100;
    analogWrite(hardware::Backlight,
                hardware::BacklightActiveLow ? 255 - duty : duty);
}

void setup()
{
    Serial.begin(115200);
    pinMode(hardware::Backlight, OUTPUT);
    analogWriteFreq(hardware::BacklightPwmFrequency);
    analogWriteRange(255);
    setBrightness(0);

    if (!display.begin(hardware::SpiFrequency))
    {
        Serial.println("LCD SPI initialization failed");
        return;
    }
    if (display.width() != 284 || display.height() != 76)
    {
        Serial.println("Unexpected LCD dimensions");
        return;
    }

    // Przy ips=true biblioteka włącza inwersję; ten tryb przywraca kolory palety.
    display.invertDisplay(true);
    setBrightness(gui::brightnessPercent());
    displayReady = true;
    gui::begin(display);
    buttonManager::begin();
    wifiManager::begin();
    timeManager::begin();
}

void loop()
{
    if (!displayReady)
    {
        return;
    }

    const buttonManager::Gesture gesture = buttonManager::update();
    if (gui::handleGesture(gesture))
    {
        setBrightness(gui::brightnessPercent());
    }

    wifiManager::update();
    const bool wifiConnected = wifiManager::isConnected();
    timeManager::update(wifiConnected);
    weatherManager::update(wifiConnected, timeManager::isSynchronized());
    gui::update(wifiConnected, timeManager::isSynchronized());
}
