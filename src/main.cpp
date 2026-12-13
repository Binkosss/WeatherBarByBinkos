#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "button_manager.h"
#include "Configs/debug_config.h"
#include "gui.h"
#include "Configs/hardware_config.h"
#include "settings_manager.h"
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

void confirmDefaultScreen()
{
    if (settingsManager::saveDefaultView(gui::defaultView()))
    {
        gui::showDefaultViewSaved();
    }
    else
    {
        gui::setDefaultView(settingsManager::defaultView());
    }
}

void setup()
{
    Serial.begin(115200);
    pinMode(hardware::Backlight, OUTPUT);
    analogWriteFreq(hardware::BacklightPwmFrequency);
    analogWriteRange(255);
    setBrightness(0);
    gui::setBrightnessPercent(settingsManager::begin());
    gui::setDefaultView(settingsManager::defaultView());

    if (!display.begin(hardware::SpiFrequency))
    {
#if DEBUG_ERRORS
        Serial.println("LCD SPI initialization failed");
#endif
        return;
    }
    if (display.width() != 284 || display.height() != 76)
    {
#if DEBUG_ERRORS
        Serial.println("Unexpected LCD dimensions");
#endif
        return;
    }

    // Przy ips=true biblioteka włącza inwersję; ten tryb przywraca kolory palety.
    display.invertDisplay(true);
    setBrightness(gui::brightnessPercent());
    displayReady = true;
    gui::begin(display);
    buttonManager::begin();
#if !DEBUG_ICONS && !DEBUG_HOME
    wifiManager::begin();
    timeManager::begin();
#endif
#if DEBUG_SYSTEM
    Serial.println("[SYSTEM] WeatherBar ready");
#endif
}

void loop()
{
    if (!displayReady)
    {
        return;
    }

#if DEBUG_ICONS
    const buttonManager::Gesture iconGesture = buttonManager::update();
    if (iconGesture == buttonManager::Gesture::SetDefaultHold)
    {
        confirmDefaultScreen();
    }
    else
    {
        gui::handleIconTestGesture(iconGesture);
    }
    gui::updateIconTest();
#else
#if DEBUG_PERFORMANCE
    static uint32_t lastLoopStartedAt = 0;
    static uint32_t reportStartedAt = 0;
    static uint32_t maximumLoopGap = 0;
    static uint32_t slowLoopCount = 0;
    const uint32_t loopStartedAt = millis();
    if (lastLoopStartedAt != 0)
    {
        const uint32_t loopGap = loopStartedAt - lastLoopStartedAt;
        if (loopGap > maximumLoopGap)
        {
            maximumLoopGap = loopGap;
        }
        if (loopGap > 50)
        {
            slowLoopCount++;
        }
    }
    lastLoopStartedAt = loopStartedAt;
    if (loopStartedAt - reportStartedAt >= 10000)
    {
        Serial.print("[PERF] Maximum loop gap: ");
        Serial.print(maximumLoopGap);
        Serial.print(" ms, gaps over 50 ms: ");
        Serial.println(slowLoopCount);
        maximumLoopGap = 0;
        slowLoopCount = 0;
        reportStartedAt = loopStartedAt;
    }
#endif

    const buttonManager::Gesture gesture = buttonManager::update();
    if (gui::handleGesture(gesture))
    {
        setBrightness(gui::brightnessPercent());
#if DEBUG_BUTTON
        Serial.print("[BUTTON] Brightness: ");
        Serial.print(gui::brightnessPercent());
        Serial.println('%');
#endif
    }
    if (gesture == buttonManager::Gesture::SetDefaultHold)
    {
        confirmDefaultScreen();
    }

#if DEBUG_HOME
    if (gui::update(true, true))
#else
    wifiManager::update();
    const bool wifiConnected = wifiManager::isConnected();
    timeManager::update(wifiConnected);
    weatherManager::update(wifiConnected, timeManager::isSynchronized());
    if (gui::update(wifiConnected, timeManager::isSynchronized()))
#endif
    {
        settingsManager::saveBrightness(gui::brightnessPercent());
    }
#endif
}
