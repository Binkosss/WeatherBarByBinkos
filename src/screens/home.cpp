#include <Arduino.h>
#include <string.h>
#include <time.h>

#include "screens/home.h"
#include "gui_common.h"
#include "Configs/debug_config.h"
#include "Configs/weather_config.h"
#include "weather_manager.h"

namespace gui
{
namespace home
{
namespace
{
constexpr int16_t CLOCK_X = 5;
constexpr int16_t CLOCK_Y = 24;
constexpr int16_t CLOCK_CELL_WIDTH = 16;
constexpr int16_t CLOCK_CELL_HEIGHT = 24;
constexpr int16_t CENTER_X = 80;
constexpr int16_t SEPARATOR_X = 207;
constexpr int16_t TEMPERATURE_CENTER = 167;
constexpr int16_t RIGHT_TEXT_X = 227;
constexpr const char *MONTHS[] = {"sty", "lut", "mar", "kwi", "maj", "cze",
                                  "lip", "sie", "wrz", "paź", "lis", "gru"};
constexpr const char *WEEKDAYS[] = {"Nd", "Pn", "Wt", "Śr", "Cz", "Pt", "So"};

char displayedClock[6] = "";
char displayedDate[20] = "";
bool lastWifiConnected = false;
bool lastStale = false;
bool lastHadWeather = false;
bool lastWasDay = true;
uint32_t lastWeatherRevision = 0;
time_t lastDisplayedMinute = -1;

#if DEBUG_HOME
time_t sampleTime(int hour, int minute)
{
    tm localTime = {};
    localTime.tm_year = 2026 - 1900;
    localTime.tm_mon = 11;
    localTime.tm_mday = 12;
    localTime.tm_hour = hour;
    localTime.tm_min = minute;
    localTime.tm_isdst = -1;
    return mktime(&localTime);
}
#endif

time_t homeTime()
{
#if DEBUG_HOME
    static const time_t fixedTime = sampleTime(13, 32);
    return fixedTime;
#else
    return time(nullptr);
#endif
}

bool isDaytime(const weatherManager::CurrentWeather &weather)
{
    const time_t now = homeTime();
    return now >= weather.sunrise && now < weather.sunset;
}

void drawClockCell(uint8_t index, char digit)
{
    int16_t cellX = CLOCK_X + index * CLOCK_CELL_WIDTH;
    if (index > 2)
    {
        cellX -= 8;
    }
    const homeGraphics::Glyph &glyph = homeGraphics::LARGE.glyphs[digit - homeGraphics::LARGE.first];
    if (digit == '-')
    {
        screen->fillRect(cellX, CLOCK_Y, CLOCK_CELL_WIDTH, CLOCK_CELL_HEIGHT, uiPalette::BACKGROUND);
        cellX += (CLOCK_CELL_WIDTH - glyph.width) / 2;
    }
    drawGlyph(cellX, CLOCK_Y - glyph.top, glyph, uiPalette::PRIMARY);
}

void drawClock(bool timeSynchronized)
{
    char date[20] = "--, -- ---";
    char clock[6] = "--:--";
    if (timeSynchronized)
    {
        const time_t now = homeTime();
        tm localTime;
        localtime_r(&now, &localTime);
        snprintf(date, sizeof(date), "%s, %02d %s", WEEKDAYS[localTime.tm_wday],
                 localTime.tm_mday, MONTHS[localTime.tm_mon]);
        snprintf(clock, sizeof(clock), "%02d:%02d", localTime.tm_hour, localTime.tm_min);
    }

    if (strcmp(date, displayedDate) != 0)
    {
        screen->fillRect(0, 0, CENTER_X, 22, uiPalette::BACKGROUND);
        drawLabel(7, 17, date, uiPalette::SECONDARY);
        strcpy(displayedDate, date);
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

void formatReading(char *text, size_t capacity, float value)
{
    // Po zaokrągleniu liczba może zyskać dodatkową cyfrę.
    const int length = snprintf(text, capacity, "%.1f", value);
    if (!isfinite(value) || length < 0 || static_cast<size_t>(length) >= capacity)
    {
        strcpy(text, "--");
    }
}

void drawCenter(bool hasWeather, const weatherManager::CurrentWeather &weather)
{
    screen->fillRect(CENTER_X, 0, SEPARATOR_X - CENTER_X, 76, uiPalette::BACKGROUND);
    char temperature[6] = "--";
    char apparent[7] = "--";
    uint8_t code = 255;
    if (hasWeather)
    {
        code = weather.weatherCode;
        formatReading(temperature, sizeof(temperature), weather.temperature);
        formatReading(apparent, sizeof(apparent), weather.apparentTemperature);
    }
    drawWeatherIcon(*screen, CENTER_X, 14, code, hasWeather && isDaytime(weather));

    const bool showUnit = strcmp(temperature, "--") != 0;
    int16_t width = labelWidth(temperature, homeGraphics::LARGE);
    if (showUnit)
    {
        width += 1 + labelWidth("°C");
    }
    const int16_t right = drawLabel(TEMPERATURE_CENTER - width / 2, 38, temperature,
                                    uiPalette::PRIMARY, homeGraphics::LARGE);
    if (showUnit)
    {
        drawLabel(right + 1, 28, "°C", uiPalette::PRIMARY);
    }

    const homeGraphics::Font *valueFont = &homeGraphics::SMALL;
    int16_t gap = 3;
    if (strlen(apparent) > 5)
    {
        valueFont = &homeGraphics::TIMES;
        gap = 1;
    }
    const bool showApparentUnit = strcmp(apparent, "--") != 0;
    width = labelWidth("Odcz.") + gap + labelWidth(apparent, *valueFont);
    if (showApparentUnit)
    {
        width += labelWidth("°C");
    }
    const int16_t valueX = drawLabel(TEMPERATURE_CENTER - width / 2, 58, "Odcz.", uiPalette::SECONDARY);
    const int16_t unitX = drawLabel(valueX + gap, 58, apparent, uiPalette::COLD, *valueFont);
    if (showApparentUnit)
    {
        drawLabel(unitX, 58, "°C", uiPalette::COLD);
    }
}

void drawRight(bool wifiConnected, bool hasWeather, bool stale,
               const weatherManager::CurrentWeather &weather)
{
    screen->fillRect(SEPARATOR_X + 1, 0, screen->width() - SEPARATOR_X - 1, 76,
                     uiPalette::BACKGROUND);
    if (!wifiConnected)
    {
        drawLabel(212, 13, "Brak Wi-Fi", uiPalette::SECONDARY);
    }
    else if (!hasWeather)
    {
        drawLabel(212, 13, "Pobieranie", uiPalette::SECONDARY);
    }
    else if (stale)
    {
        drawLabel(212, 13, "Nieaktualne", uiPalette::SECONDARY);
    }

    char humidity[4] = "--";
    char wind[6] = "--";
    char sunrise[6] = "--:--";
    char sunset[6] = "--:--";
    if (hasWeather)
    {
        snprintf(humidity, sizeof(humidity), "%u", static_cast<unsigned>(weather.humidity));
        formatReading(wind, sizeof(wind), weather.windSpeed);
        tm localTime;
        localtime_r(&weather.sunrise, &localTime);
        strftime(sunrise, sizeof(sunrise), "%H:%M", &localTime);
        localtime_r(&weather.sunset, &localTime);
        strftime(sunset, sizeof(sunset), "%H:%M", &localTime);
    }

    drawGlyph(213, 15, homeGraphics::DROP, uiPalette::COLD);
    drawGlyph(211, 33, homeGraphics::WIND, uiPalette::WIND);
    drawGlyph(211, 55, homeGraphics::SUN, uiPalette::SUN);
    const int16_t percentX = drawLabel(RIGHT_TEXT_X, 25, humidity, uiPalette::PRIMARY);
    drawLabel(percentX + 2, 25, "%", uiPalette::PRIMARY);
    const int16_t unitX = drawLabel(RIGHT_TEXT_X, 43, wind, uiPalette::PRIMARY);
    drawGlyph(unitX + 2, 43, homeGraphics::KMH, uiPalette::CLOUD);
    drawLabel(225, 63, sunrise, uiPalette::PRIMARY, homeGraphics::TIMES);
    drawLabel(251, 63, "/", uiPalette::SECONDARY, homeGraphics::TIMES);
    drawLabel(256, 63, sunset, uiPalette::PRIMARY, homeGraphics::TIMES);
}
}

void invalidate()
{
    // Po zmianie widoku zawartość LCD nie odpowiada już pamięci wyrenderowanych znaków.
    memset(displayedClock, 0, sizeof(displayedClock));
    displayedDate[0] = '\0';
}

void draw(bool wifiConnected, bool timeSynchronized)
{
#if DEBUG_HOME
    const weatherManager::CurrentWeather weather = {
        0.2f, -5.2f, 80, 2, 19.7f, sampleTime(7, 51), sampleTime(15, 28)};
    const bool hasWeather = true;
    const bool stale = false;
#else
    weatherManager::CurrentWeather weather = {};
    const bool hasWeather = weatherManager::getCurrent(weather);
    const bool stale = weatherManager::isStale();
#endif
    screen->fillScreen(uiPalette::BACKGROUND);
    drawSeparator(*screen, SEPARATOR_X, 10, 56);
    drawClock(timeSynchronized);
    drawGlyph(7, 56, homeGraphics::PIN, uiPalette::SECONDARY);
    drawLabel(20, 66, weatherConfig::LOCATION_NAME, uiPalette::PRIMARY);
    drawCenter(hasWeather, weather);
    drawRight(wifiConnected, hasWeather, stale, weather);
    lastWifiConnected = wifiConnected;
    lastHadWeather = hasWeather;
    lastStale = stale;
    lastWasDay = hasWeather && timeSynchronized && isDaytime(weather);
#if !DEBUG_HOME
    lastWeatherRevision = weatherManager::revision();
#endif
    lastDisplayedMinute = -1;
    if (timeSynchronized)
    {
        lastDisplayedMinute = homeTime() / 60;
    }
}

void update(bool wifiConnected, bool timeSynchronized)
{
#if !DEBUG_HOME
    time_t minute = -1;
    if (timeSynchronized)
    {
        minute = homeTime() / 60;
    }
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
#endif
}
}
}
