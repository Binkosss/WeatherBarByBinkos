#include <Arduino.h>
#include <string.h>
#include <time.h>

#include "gui.h"
#include "debug_config.h"
#include "FreeSansBold10pt7b.h"
#include "ui_config.h"
#include "weather_manager.h"

namespace gui
{
namespace
{
constexpr uint8_t HOME_VIEW = 0;
constexpr int16_t CLOCK_X = 9;
constexpr int16_t CLOCK_Y = 23;
constexpr int16_t CLOCK_CELL_WIDTH = 16;
constexpr int16_t CLOCK_CELL_HEIGHT = 24;
constexpr const char *WEEKDAYS[] = {"Nd", "Pn", "Wt", "Śr", "Cz", "Pt", "So"};

Arduino_GFX *screen = nullptr;
uint8_t currentView = HOME_VIEW;
uint8_t defaultViewId = HOME_VIEW;
uint8_t brightnessIndex = 0;
bool brightnessMode = false;
bool defaultMessageVisible = false;
Arduino_Canvas clockCanvas(CLOCK_CELL_WIDTH, CLOCK_CELL_HEIGHT, nullptr);
bool clockCanvasReady = false;
char displayedClock[6] = "";
char displayedDate[20] = "";
bool lastWifiConnected = false;
bool lastStale = false;
bool lastHadWeather = false;
bool lastWasDay = true;
uint32_t brightnessLastInteractionAt = 0;
uint32_t defaultMessageStartedAt = 0;
uint32_t lastInteractionAt = 0;
uint32_t lastWeatherRevision = 0;
time_t lastDisplayedMinute = -1;

#if DEBUG_ICONS
constexpr uint32_t ICON_TEST_INTERVAL_MS = 3000;
struct IconTestCase
{
    uint8_t weatherCode;
    const char *name;
};

constexpr IconTestCase ICON_TEST_CASES[] = {
    {0, "Bezchmurnie"},
    {1, "Prawie bezchmurnie"},
    {2, "Częściowe zachmurzenie"},
    {3, "Pochmurno"},
    {45, "Mgła"},
    {48, "Mgła z szadzią"},
    {51, "Lekka mżawka"},
    {53, "Umiarkowana mżawka"},
    {55, "Silna mżawka"},
    {56, "Marznąca mżawka"},
    {57, "Silna marznąca mżawka"},
    {61, "Lekki deszcz"},
    {63, "Umiarkowany deszcz"},
    {65, "Silny deszcz"},
    {66, "Marznący deszcz"},
    {67, "Silny marznący deszcz"},
    {71, "Lekki śnieg"},
    {73, "Umiarkowany śnieg"},
    {75, "Silny śnieg"},
    {77, "Ziarna śnieżne"},
    {80, "Lekki przelotny deszcz"},
    {81, "Przelotny deszcz"},
    {82, "Silny przelotny deszcz"},
    {85, "Lekki przelotny śnieg"},
    {86, "Silny przelotny śnieg"},
    {95, "Burza"},
    {96, "Burza z lekkim gradem"},
    {99, "Burza z silnym gradem"},
    {255, "Nieznany kod"}
};
constexpr uint8_t ICON_TEST_COUNT = sizeof(ICON_TEST_CASES) / sizeof(ICON_TEST_CASES[0]) * 2;
uint8_t iconTestIndex = 0;
uint32_t iconShownAt = 0;
bool iconTestPaused = false;
#endif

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

void invalidateRenderedHome()
{
    // Po zmianie widoku zawartość LCD nie odpowiada już pamięci wyrenderowanych znaków.
    memset(displayedClock, 0, sizeof(displayedClock));
    displayedDate[0] = '\0';
}

void drawClockCell(uint8_t index, char digit)
{
    clockCanvas.fillScreen(uiPalette::BACKGROUND);
    clockCanvas.setFont(&FreeSansBold10pt7b);
    clockCanvas.setTextSize(1);
    clockCanvas.setTextColor(uiPalette::PRIMARY);
    char glyph[2] = {digit, '\0'};
    int16_t boundsX;
    int16_t boundsY;
    uint16_t boundsWidth;
    uint16_t boundsHeight;
    clockCanvas.getTextBounds(glyph, 0, 0, &boundsX, &boundsY,
                              &boundsWidth, &boundsHeight);
    const int16_t cursorX = (CLOCK_CELL_WIDTH - boundsWidth) / 2 - boundsX;
    const int16_t cursorY = (CLOCK_CELL_HEIGHT - boundsHeight) / 2 - boundsY;
    clockCanvas.setCursor(cursorX, cursorY);
    clockCanvas.print(glyph);
    screen->draw16bitRGBBitmap(CLOCK_X + index * CLOCK_CELL_WIDTH, CLOCK_Y,
                               clockCanvas.getFramebuffer(), CLOCK_CELL_WIDTH,
                               CLOCK_CELL_HEIGHT);
}

void drawClock(bool timeSynchronized)
{
    char date[20] = "--.--";
    char clock[6] = "--:--";
    if (timeSynchronized)
    {
        const time_t now = time(nullptr);
        tm localTime;
        localtime_r(&now, &localTime);
        snprintf(date, sizeof(date), "%s %02d.%02d", WEEKDAYS[localTime.tm_wday],
                 localTime.tm_mday, localTime.tm_mon + 1);
        snprintf(clock, sizeof(clock), "%02d:%02d", localTime.tm_hour, localTime.tm_min);
    }

    if (strcmp(date, displayedDate) != 0)
    {
        screen->fillRect(0, 0, 98, 20, uiPalette::BACKGROUND);
        drawText(*screen, 4, 7, date, 1, uiPalette::SECONDARY);
        strcpy(displayedDate, date);
    }

    if (!clockCanvasReady)
    {
        if (strcmp(clock, displayedClock) != 0)
        {
            screen->fillRect(4, CLOCK_Y, 90, CLOCK_CELL_HEIGHT, uiPalette::BACKGROUND);
            drawText(*screen, 4, CLOCK_Y, clock, 3, uiPalette::PRIMARY);
            strcpy(displayedClock, clock);
        }
        return;
    }

    for (uint8_t index = 0; index < 5; index++)
    {
        if (clock[index] != displayedClock[index])
        {
            drawClockCell(index, clock[index]);
        }
    }
    strcpy(displayedClock, clock);
}

void drawCenter(bool hasWeather, const weatherManager::CurrentWeather &weather)
{
    screen->fillRect(100, 0, 102, 76, uiPalette::BACKGROUND);
    if (!hasWeather)
    {
        drawWeatherIcon(*screen, 102, 22, 255, true);
        drawText(*screen, 145, 24, "--", 2, uiPalette::PRIMARY);
        drawText(*screen, 143, 52, "Odczuwalna", 1, uiPalette::SECONDARY, 5);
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
    drawText(*screen, 143, 52, "Odczuwalna", 1, uiPalette::SECONDARY, 5);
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

    if (!wifiConnected)
    {
        drawText(*screen, 207, 0, "Brak połączenia", 1, uiPalette::SECONDARY, 5);
    }
    else if (!hasWeather)
    {
        drawText(*screen, 224, 0, "Pobieranie", 1, uiPalette::SECONDARY);
    }
    else if (stale)
    {
        drawText(*screen, 218, 0, "Nieaktualne", 1, uiPalette::SECONDARY);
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
    const bool stale = weatherManager::isStale();
    screen->fillScreen(uiPalette::BACKGROUND);
    invalidateRenderedHome();
    drawSeparator(*screen, 98, 10, 56);
    drawSeparator(*screen, 202, 10, 56);
    drawClock(timeSynchronized);
    drawText(*screen, 4, 60, "Gdynia", 1, uiPalette::SECONDARY);
    drawCenter(hasWeather, weather);
    drawRight(wifiConnected, hasWeather, stale, weather);
    lastWifiConnected = wifiConnected;
    lastHadWeather = hasWeather;
    lastStale = stale;
    lastWasDay = hasWeather && timeSynchronized && isDaytime(weather);
    lastWeatherRevision = weatherManager::revision();
    lastDisplayedMinute = timeSynchronized ? time(nullptr) / 60 : -1;
}

void drawBrightnessLevel()
{
    screen->fillRect(85, 23, 114, 28, uiPalette::BACKGROUND);
    char percentage[6];
    snprintf(percentage, sizeof(percentage), "%u%%", static_cast<unsigned>(brightnessPercent()));
    const int16_t textWidth = strlen(percentage) * 18;
    drawText(*screen, (284 - textWidth) / 2, 24, percentage, 3, uiPalette::PRIMARY);

    screen->fillRect(52, 54, 180, 11, uiPalette::BACKGROUND);
    screen->drawRect(52, 54, 180, 11, uiPalette::SEPARATOR);
    screen->fillRect(55, 57, 174 * brightnessPercent() / 100, 5, uiPalette::HIGH_CLOUD);
}

void drawBrightnessScreen()
{
    invalidateRenderedHome();
    screen->fillScreen(uiPalette::BACKGROUND);
    drawText(*screen, 100, 7, "Jasność ekranu", 1, uiPalette::SECONDARY);
    drawBrightnessLevel();
    drawText(*screen, 103, 68, "Zapis po 10 s", 1, uiPalette::SECONDARY);
}

void drawDefaultMessage()
{
    screen->fillRect(20, 52, 244, 22, uiPalette::BACKGROUND);
    screen->drawRoundRect(20, 52, 244, 22, 4, uiPalette::SEPARATOR);
    drawText(*screen, 67, 59, "Ustawiono ekran domyślny", 1, uiPalette::HIGH_CLOUD);
}

#if DEBUG_ICONS
void drawIconTestScreen()
{
    // Dwa kolejne testy używają tego samego kodu WMO: najpierw dzień, potem noc.
    const IconTestCase &testCase = ICON_TEST_CASES[iconTestIndex / 2];
    const bool isDay = (iconTestIndex % 2) == 0;
    const char *variant = "Noc";
    if (isDay)
    {
        variant = "Dzień";
    }
    screen->fillScreen(uiPalette::BACKGROUND);
    drawWeatherIcon(*screen, 9, 20, testCase.weatherCode, isDay);
    drawText(*screen, 65, 10, testCase.name, 1, uiPalette::PRIMARY);

    char details[24];
    snprintf(details, sizeof(details), "WMO %u | %s",
             static_cast<unsigned>(testCase.weatherCode), variant);
    drawText(*screen, 65, 29, details, 1, uiPalette::SECONDARY);
    snprintf(details, sizeof(details), "Ikona %u/%u",
             static_cast<unsigned>(iconTestIndex + 1), static_cast<unsigned>(ICON_TEST_COUNT));
    drawText(*screen, 65, 47, details, 1, uiPalette::HIGH_CLOUD);
    if (iconTestPaused)
    {
        drawText(*screen, 65, 63, "Pauza", 1, uiPalette::SUN);
    }

    iconShownAt = millis();
    Serial.print("[ICONS] ");
    Serial.print(iconTestIndex + 1);
    Serial.print('/');
    Serial.print(ICON_TEST_COUNT);
    Serial.print(" WMO=");
    Serial.print(testCase.weatherCode);
    Serial.print(' ');
    Serial.print(variant);
    Serial.print(' ');
    Serial.println(testCase.name);
}

void advanceIconTest()
{
    iconTestIndex = (iconTestIndex + 1) % ICON_TEST_COUNT;
    drawIconTestScreen();
}
#endif
}

void drawText(Arduino_GFX &display, int16_t x, int16_t y, const char *text,
              uint8_t size, uint16_t color, uint8_t advance)
{
    display.setTextSize(size);
    display.setTextColor(color);
    int16_t letterX = x;
    for (const uint8_t *cursor = reinterpret_cast<const uint8_t *>(text); *cursor != 0; cursor++)
    {
        uint16_t code = *cursor;
        if ((*cursor & 0xE0) == 0xC0 && cursor[1] != 0)
        {
            code = ((*cursor & 0x1F) << 6) | (cursor[1] & 0x3F);
            cursor++;
        }

        char glyph = '?';
        char accent = 0;
        if (code < 128)
        {
            glyph = static_cast<char>(code);
        }
        else
        {
            // Wbudowany font nie zawiera polskich liter, więc dorysowujemy znaki diakrytyczne.
            switch (code)
            {
            case 0x104: glyph = 'A'; accent = 'o'; break;
            case 0x105: glyph = 'a'; accent = 'o'; break;
            case 0x106: glyph = 'C'; accent = 'a'; break;
            case 0x107: glyph = 'c'; accent = 'a'; break;
            case 0x118: glyph = 'E'; accent = 'o'; break;
            case 0x119: glyph = 'e'; accent = 'o'; break;
            case 0x141: glyph = 'L'; accent = 'l'; break;
            case 0x142: glyph = 'l'; accent = 'l'; break;
            case 0x143: glyph = 'N'; accent = 'a'; break;
            case 0x144: glyph = 'n'; accent = 'a'; break;
            case 0xD3: glyph = 'O'; accent = 'a'; break;
            case 0xF3: glyph = 'o'; accent = 'a'; break;
            case 0x15A: glyph = 'S'; accent = 'a'; break;
            case 0x15B: glyph = 's'; accent = 'a'; break;
            case 0x179: glyph = 'Z'; accent = 'a'; break;
            case 0x17A: glyph = 'z'; accent = 'a'; break;
            case 0x17B: glyph = 'Z'; accent = 'd'; break;
            case 0x17C: glyph = 'z'; accent = 'd'; break;
            default: break;
            }
        }

        display.setCursor(letterX, y);
        display.write(glyph);
        if (accent == 'a')
        {
            display.drawLine(letterX + 3 * size, y - size,
                             letterX + 4 * size, y - 2 * size, color);
        }
        else if (accent == 'o')
        {
            display.drawLine(letterX + 3 * size, y + 7 * size,
                             letterX + 4 * size, y + 8 * size, color);
        }
        else if (accent == 'l')
        {
            display.drawLine(letterX + size, y + 4 * size,
                             letterX + 4 * size, y + 2 * size, color);
        }
        else if (accent == 'd')
        {
            display.fillRect(letterX + 3 * size, y - 2 * size, size, size, color);
        }
        letterX += advance * size;
    }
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
    currentView = defaultViewId;
    screen->setTextWrap(false);
    clockCanvasReady = clockCanvas.begin() && clockCanvas.getFramebuffer() != nullptr;
    if (!clockCanvasReady)
    {
#if DEBUG_ERRORS
        Serial.println("[GUI] Clock canvas allocation failed");
#endif
    }
    lastInteractionAt = millis();
#if DEBUG_ICONS
    drawIconTestScreen();
#else
    drawHome(false, false);
#if DEBUG_GUI
    Serial.println("[GUI] Home ready");
#endif
#endif
}

#if DEBUG_ICONS
void handleIconTestGesture(buttonManager::Gesture gesture)
{
    if (gesture == buttonManager::Gesture::SingleTap)
    {
        advanceIconTest();
    }
    else if (gesture == buttonManager::Gesture::BrightnessHold)
    {
        iconTestPaused = !iconTestPaused;
        drawIconTestScreen();
    }
}

void updateIconTest()
{
    if (!iconTestPaused && millis() - iconShownAt >= ICON_TEST_INTERVAL_MS)
    {
        advanceIconTest();
    }
}
#endif

void setBrightnessPercent(uint8_t percent)
{
    for (uint8_t index = 0; index < sizeof(uiConfig::BRIGHTNESS_LEVELS); index++)
    {
        if (uiConfig::BRIGHTNESS_LEVELS[index] == percent)
        {
            brightnessIndex = index;
            return;
        }
    }
}

void setDefaultView(uint8_t viewId)
{
    if (viewId < uiConfig::VIEW_COUNT)
    {
        defaultViewId = viewId;
    }
}

uint8_t defaultView()
{
    return defaultViewId;
}

void showDefaultViewSaved()
{
    defaultMessageVisible = true;
    defaultMessageStartedAt = millis();
    drawDefaultMessage();
}

bool handleGesture(buttonManager::Gesture gesture)
{
    if (gesture == buttonManager::Gesture::None)
    {
        return false;
    }

    if (brightnessMode)
    {
        if (gesture == buttonManager::Gesture::SingleTap)
        {
            brightnessIndex = (brightnessIndex + 1) % sizeof(uiConfig::BRIGHTNESS_LEVELS);
            brightnessLastInteractionAt = millis();
            drawBrightnessLevel();
#if DEBUG_SETTINGS
            Serial.print("[SETTINGS] Brightness: ");
            Serial.print(brightnessPercent());
            Serial.println('%');
#endif
            return true;
        }
        return false;
    }

    lastInteractionAt = millis();
    if (gesture == buttonManager::Gesture::SingleTap)
    {
        const uint8_t nextView = (currentView + 1) % uiConfig::VIEW_COUNT;
        if (nextView != currentView)
        {
            currentView = nextView;
            drawHome(lastWifiConnected, lastDisplayedMinute >= 0);
        }
    }
    else if (gesture == buttonManager::Gesture::BrightnessHold)
    {
        brightnessMode = true;
        defaultMessageVisible = false;
        brightnessLastInteractionAt = millis();
        buttonManager::setBrightnessMode(true);
        drawBrightnessScreen();
#if DEBUG_SETTINGS
        Serial.println("[SETTINGS] Brightness mode entered");
#endif
    }
    else if (gesture == buttonManager::Gesture::SetDefaultHold)
    {
        defaultViewId = currentView;
    }

    return false;
}

bool update(bool wifiConnected, bool timeSynchronized)
{
    const uint32_t now = millis();
    if (brightnessMode)
    {
        lastWifiConnected = wifiConnected;
        if (!buttonManager::isPressed() &&
            now - brightnessLastInteractionAt >= uiConfig::BRIGHTNESS_TIMEOUT_MS)
        {
            brightnessMode = false;
            buttonManager::setBrightnessMode(false);
            lastInteractionAt = now;
            drawHome(wifiConnected, timeSynchronized);
#if DEBUG_SETTINGS
            Serial.println("[SETTINGS] Brightness mode exited");
#endif
            return true;
        }
        return false;
    }

    if (defaultMessageVisible)
    {
        if (now - defaultMessageStartedAt >= uiConfig::DEFAULT_SCREEN_MESSAGE_MS)
        {
            defaultMessageVisible = false;
            drawHome(wifiConnected, timeSynchronized);
        }
        else
        {
            return false;
        }
    }

    if (currentView != defaultViewId &&
        now - lastInteractionAt >= uiConfig::HOME_TIMEOUT_MS)
    {
        currentView = defaultViewId;
        drawHome(wifiConnected, timeSynchronized);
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
        wifiConnected != lastWifiConnected)
    {
        drawRight(wifiConnected, hasWeather, stale, weather);
    }

    lastHadWeather = hasWeather;
    lastStale = stale;
    lastWifiConnected = wifiConnected;
    return false;
}

uint8_t brightnessPercent()
{
    return uiConfig::BRIGHTNESS_LEVELS[brightnessIndex];
}
}
