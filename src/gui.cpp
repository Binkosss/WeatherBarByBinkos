#include <Arduino.h>
#include <string.h>
#include <time.h>

#include "gui.h"
#include "ui_config.h"
#include "weather_manager.h"

namespace gui
{
namespace
{
constexpr uint8_t HOME_VIEW = 0;
constexpr uint8_t VIEW_COUNT = 1;
constexpr uint8_t BRIGHTNESS_LEVELS[] = {10, 25, 50, 75, 100};
constexpr const char *WEEKDAYS[] = {"Nd", "Pn", "Wt", "Sr", "Cz", "Pt", "So"};

Arduino_GFX *screen = nullptr;
uint8_t currentView = HOME_VIEW;
uint8_t brightnessIndex = 2;
bool pinned = false;
bool brightnessMessageVisible = false;
bool lastWifiConnected = false;
bool lastStale = false;
bool lastHadWeather = false;
bool lastWasDay = true;
uint32_t brightnessMessageStartedAt = 0;
uint32_t lastInteractionAt = 0;
uint32_t lastWeatherRevision = 0;
time_t lastDisplayedMinute = -1;

void drawSun(Arduino_GFX &display, int16_t x, int16_t y)
{
    display.fillCircle(x, y, 7, uiPalette::SUN);
    display.drawLine(x, y - 12, x, y - 10, uiPalette::SUN);
    display.drawLine(x, y + 10, x, y + 12, uiPalette::SUN);
    display.drawLine(x - 12, y, x - 10, y, uiPalette::SUN);
    display.drawLine(x + 10, y, x + 12, y, uiPalette::SUN);
    display.drawLine(x - 8, y - 8, x - 7, y - 7, uiPalette::SUN);
    display.drawLine(x + 7, y - 7, x + 8, y - 8, uiPalette::SUN);
}

void drawMoon(Arduino_GFX &display, int16_t x, int16_t y)
{
    display.fillCircle(x, y, 9, uiPalette::COLD);
    display.fillCircle(x + 4, y - 4, 8, uiPalette::BACKGROUND);
}

void drawCloud(Arduino_GFX &display, int16_t x, int16_t y)
{
    display.fillCircle(x + 9, y + 16, 7, uiPalette::CLOUD);
    display.fillCircle(x + 19, y + 12, 9, uiPalette::CLOUD);
    display.fillCircle(x + 29, y + 17, 7, uiPalette::CLOUD);
    display.fillRect(x + 7, y + 16, 25, 9, uiPalette::CLOUD);
}

void drawDrop(Arduino_GFX &display, int16_t x, int16_t y, uint16_t color)
{
    display.drawLine(x + 4, y, x, y + 7, color);
    display.drawLine(x + 4, y, x + 8, y + 7, color);
    display.drawCircle(x + 4, y + 7, 4, color);
}

void drawWind(Arduino_GFX &display, int16_t x, int16_t y)
{
    display.drawFastHLine(x, y + 2, 11, uiPalette::WIND);
    display.drawFastHLine(x + 2, y + 5, 12, uiPalette::WIND);
    display.drawFastHLine(x, y + 8, 9, uiPalette::WIND);
}

bool isDaytime(const weatherManager::CurrentWeather &weather)
{
    const time_t now = time(nullptr);
    return now >= weather.sunrise && now < weather.sunset;
}

void drawClock(bool timeSynchronized)
{
    screen->fillRect(0, 0, 98, 76, uiPalette::BACKGROUND);
    if (!timeSynchronized)
    {
        drawText(*screen, 4, 7, "--.--", 1, uiPalette::SECONDARY);
        drawText(*screen, 4, 24, "--:--", 3, uiPalette::PRIMARY);
    }
    else
    {
        const time_t now = time(nullptr);
        tm localTime;
        localtime_r(&now, &localTime);
        char date[20];
        snprintf(date, sizeof(date), "%s %02d.%02d", WEEKDAYS[localTime.tm_wday],
                 localTime.tm_mday, localTime.tm_mon + 1);
        char clock[6];
        snprintf(clock, sizeof(clock), "%02d:%02d", localTime.tm_hour, localTime.tm_min);
        drawText(*screen, 4, 7, date, 1, uiPalette::SECONDARY);
        drawText(*screen, 4, 24, clock, 3, uiPalette::PRIMARY);
    }
    drawText(*screen, 4, 60, "Gdynia", 1, uiPalette::SECONDARY);
}

void drawCenter(bool hasWeather, const weatherManager::CurrentWeather &weather)
{
    screen->fillRect(100, 0, 102, 76, uiPalette::BACKGROUND);
    if (!hasWeather)
    {
        drawWeatherIcon(*screen, 102, 22, 255, true);
        drawText(*screen, 145, 24, "--", 2, uiPalette::PRIMARY);
        drawText(*screen, 145, 52, "Odcz.", 1, uiPalette::SECONDARY);
        drawText(*screen, 145, 63, "-- C", 1, uiPalette::COLD);
        return;
    }

    drawWeatherIcon(*screen, 102, 22, weather.weatherCode, isDaytime(weather));

    char temperature[12];
    dtostrf(weather.temperature, 0, 1, temperature);
    const int16_t temperatureWidth = strlen(temperature) * 12;
    int16_t temperatureX = 143;
    if (temperatureWidth > 55)
    {
        temperatureX = 140;
    }
    drawText(*screen, temperatureX, 23, temperature, 2, uiPalette::PRIMARY);
    if (temperatureX + temperatureWidth < 194)
    {
        drawText(*screen, temperatureX + temperatureWidth + 2, 25, "C", 1, uiPalette::SECONDARY);
    }
    else
    {
        drawText(*screen, 191, 43, "C", 1, uiPalette::SECONDARY);
    }

    char apparentTemperature[12];
    dtostrf(weather.apparentTemperature, 0, 1, apparentTemperature);
    drawText(*screen, 143, 52, "Odcz.", 1, uiPalette::SECONDARY);
    drawText(*screen, 143, 63, apparentTemperature, 1, uiPalette::COLD);
    const int16_t apparentWidth = strlen(apparentTemperature) * 6;
    if (143 + apparentWidth + 8 < 202)
    {
        drawText(*screen, 143 + apparentWidth + 3, 63, "C", 1, uiPalette::COLD);
    }
}

void drawRight(bool wifiConnected, bool hasWeather, bool stale,
               const weatherManager::CurrentWeather &weather)
{
    screen->fillRect(204, 0, 80, 76, uiPalette::BACKGROUND);

    if (brightnessMessageVisible)
    {
        char brightness[12];
        snprintf(brightness, sizeof(brightness), "JAS %u%%",
                 static_cast<unsigned>(brightnessPercent()));
        drawText(*screen, 233, 0, brightness, 1, uiPalette::SUN);
    }
    else if (!wifiConnected)
    {
        drawText(*screen, 263, 0, "OFF", 1, uiPalette::SECONDARY);
    }
    else if (!hasWeather)
    {
        drawText(*screen, 257, 0, "BRAK", 1, uiPalette::SECONDARY);
    }
    else if (stale)
    {
        drawText(*screen, 251, 0, "STARE", 1, uiPalette::SECONDARY);
    }

    drawDrop(*screen, 208, 12, uiPalette::COLD);
    drawWind(*screen, 208, 32);
    screen->drawFastHLine(207, 63, 13, uiPalette::SUN);
    screen->drawCircle(213, 59, 4, uiPalette::SUN);

    if (!hasWeather)
    {
        drawText(*screen, 225, 15, "--%", 1, uiPalette::PRIMARY);
        drawText(*screen, 225, 35, "-- km/h", 1, uiPalette::PRIMARY);
        drawText(*screen, 225, 51, "--:--", 1, uiPalette::PRIMARY);
        drawText(*screen, 225, 63, "--:--", 1, uiPalette::SECONDARY);
        return;
    }

    char humidity[8];
    snprintf(humidity, sizeof(humidity), "%u%%", static_cast<unsigned>(weather.humidity));
    drawText(*screen, 225, 15, humidity, 1, uiPalette::PRIMARY);

    char wind[12];
    dtostrf(weather.windSpeed, 0, 1, wind);
    drawText(*screen, 225, 35, wind, 1, uiPalette::PRIMARY);
    const int16_t windWidth = strlen(wind) * 6;
    if (225 + windWidth + 24 <= 284)
    {
        drawText(*screen, 225 + windWidth + 3, 35, "km/h", 1, uiPalette::SECONDARY);
    }

    tm localTime;
    char sunTime[6];
    localtime_r(&weather.sunrise, &localTime);
    strftime(sunTime, sizeof(sunTime), "%H:%M", &localTime);
    drawText(*screen, 225, 51, sunTime, 1, uiPalette::PRIMARY);
    localtime_r(&weather.sunset, &localTime);
    strftime(sunTime, sizeof(sunTime), "%H:%M", &localTime);
    drawText(*screen, 225, 63, sunTime, 1, uiPalette::SECONDARY);
}

void drawHome(bool wifiConnected, bool timeSynchronized)
{
    weatherManager::CurrentWeather weather = {};
    const bool hasWeather = weatherManager::getCurrent(weather);
    screen->fillScreen(uiPalette::BACKGROUND);
    drawSeparator(*screen, 98, 10, 56);
    drawSeparator(*screen, 202, 10, 56);
    drawClock(timeSynchronized);
    drawCenter(hasWeather, weather);
    drawRight(wifiConnected, hasWeather, weatherManager::isStale(), weather);
}
}

void drawText(Arduino_GFX &display, int16_t x, int16_t y, const char *text,
              uint8_t size, uint16_t color)
{
    display.setTextSize(size);
    display.setTextColor(color);
    display.setCursor(x, y);
    display.print(text);
}

void drawSeparator(Arduino_GFX &display, int16_t x, int16_t y, int16_t height)
{
    display.drawFastVLine(x, y, height, uiPalette::SEPARATOR);
}

void drawWeatherIcon(Arduino_GFX &display, int16_t x, int16_t y,
                     uint8_t weatherCode, bool isDay)
{
    if (weatherCode == 0)
    {
        if (isDay)
        {
            drawSun(display, x + 18, y + 17);
        }
        else
        {
            drawMoon(display, x + 18, y + 17);
        }
        return;
    }

    if (weatherCode <= 2)
    {
        if (isDay)
        {
            drawSun(display, x + 25, y + 10);
        }
        else
        {
            drawMoon(display, x + 25, y + 10);
        }
        drawCloud(display, x, y + 4);
        return;
    }

    if (weatherCode == 3)
    {
        drawCloud(display, x, y + 4);
        return;
    }

    if (weatherCode == 45 || weatherCode == 48)
    {
        drawCloud(display, x, y);
        display.drawFastHLine(x + 7, y + 29, 25, uiPalette::SECONDARY);
        display.drawFastHLine(x + 10, y + 32, 19, uiPalette::SECONDARY);
        return;
    }

    if ((weatherCode >= 51 && weatherCode <= 67) ||
        (weatherCode >= 80 && weatherCode <= 82))
    {
        drawCloud(display, x, y);
        display.drawLine(x + 13, y + 28, x + 10, y + 32, uiPalette::COLD);
        display.drawLine(x + 23, y + 28, x + 20, y + 32, uiPalette::COLD);
        display.drawLine(x + 31, y + 28, x + 28, y + 32, uiPalette::COLD);
        return;
    }

    if ((weatherCode >= 71 && weatherCode <= 77) ||
        (weatherCode >= 85 && weatherCode <= 86))
    {
        drawCloud(display, x, y);
        display.drawLine(x + 12, y + 28, x + 12, y + 32, uiPalette::COLD);
        display.drawLine(x + 10, y + 30, x + 14, y + 30, uiPalette::COLD);
        display.drawLine(x + 27, y + 28, x + 27, y + 32, uiPalette::COLD);
        display.drawLine(x + 25, y + 30, x + 29, y + 30, uiPalette::COLD);
        return;
    }

    if (weatherCode >= 95 && weatherCode <= 99)
    {
        drawCloud(display, x, y);
        display.drawLine(x + 20, y + 26, x + 16, y + 31, uiPalette::SUN);
        display.drawLine(x + 16, y + 31, x + 23, y + 29, uiPalette::SUN);
        display.drawLine(x + 23, y + 29, x + 19, y + 34, uiPalette::SUN);
        return;
    }

    drawText(display, x + 12, y + 9, "?", 2, uiPalette::SECONDARY);
}

void begin(Arduino_GFX &display)
{
    screen = &display;
    lastInteractionAt = millis();
    drawHome(false, false);
}

bool handleGesture(buttonManager::Gesture gesture)
{
    if (gesture == buttonManager::Gesture::None)
    {
        return false;
    }

    lastInteractionAt = millis();
    if (gesture == buttonManager::Gesture::SingleTap)
    {
        const uint8_t nextView = (currentView + 1) % VIEW_COUNT;
        if (nextView != currentView)
        {
            currentView = nextView;
            pinned = false;
            drawHome(lastWifiConnected, lastDisplayedMinute >= 0);
        }
    }
    else if (gesture == buttonManager::Gesture::DoubleTap)
    {
        if (currentView != HOME_VIEW || pinned)
        {
            currentView = HOME_VIEW;
            pinned = false;
            drawHome(lastWifiConnected, lastDisplayedMinute >= 0);
        }
    }
    else if (gesture == buttonManager::Gesture::PinHold)
    {
        if (currentView != HOME_VIEW)
        {
            pinned = !pinned;
        }
    }
    else if (gesture == buttonManager::Gesture::BrightnessHold)
    {
        brightnessIndex = (brightnessIndex + 1) % (sizeof(BRIGHTNESS_LEVELS) / sizeof(BRIGHTNESS_LEVELS[0]));
        brightnessMessageVisible = true;
        brightnessMessageStartedAt = millis();
        weatherManager::CurrentWeather weather = {};
        const bool hasWeather = weatherManager::getCurrent(weather);
        drawRight(lastWifiConnected, hasWeather, weatherManager::isStale(), weather);
        return true;
    }

    return false;
}

void update(bool wifiConnected, bool timeSynchronized)
{
    const uint32_t now = millis();
    if (currentView != HOME_VIEW && !pinned &&
        now - lastInteractionAt >= uiConfig::HOME_TIMEOUT_MS)
    {
        currentView = HOME_VIEW;
        drawHome(wifiConnected, timeSynchronized);
    }

    bool messageExpired = false;
    if (brightnessMessageVisible &&
        now - brightnessMessageStartedAt >= uiConfig::BRIGHTNESS_MESSAGE_MS)
    {
        brightnessMessageVisible = false;
        messageExpired = true;
    }

    const time_t minute = timeSynchronized ? time(nullptr) / 60 : -1;
    if (minute != lastDisplayedMinute)
    {
        lastDisplayedMinute = minute;
        drawClock(timeSynchronized);
    }

    weatherManager::CurrentWeather weather = {};
    const bool hasWeather = weatherManager::getCurrent(weather);
    const bool stale = weatherManager::isStale();
    const bool day = hasWeather && timeSynchronized && isDaytime(weather);
    const uint32_t weatherRevision = weatherManager::revision();
    const bool weatherChanged = weatherRevision != lastWeatherRevision;

    if (weatherChanged ||
        (hasWeather && day != lastWasDay))
    {
        drawCenter(hasWeather, weather);
        lastWeatherRevision = weatherRevision;
        lastWasDay = day;
    }

    if (weatherChanged ||
        hasWeather != lastHadWeather || stale != lastStale ||
        wifiConnected != lastWifiConnected || messageExpired)
    {
        drawRight(wifiConnected, hasWeather, stale, weather);
    }

    lastHadWeather = hasWeather;
    lastStale = stale;
    lastWifiConnected = wifiConnected;
}

uint8_t brightnessPercent()
{
    return BRIGHTNESS_LEVELS[brightnessIndex];
}
}
