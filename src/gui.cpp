#include <Arduino.h>
#include <string.h>
#include <time.h>

#include "gui.h"
#include "debug_config.h"
#include "home_graphics.h"
#include "weather_icons.h"
#include "ui_config.h"
#include "weather_manager.h"

namespace gui
{
namespace
{
constexpr uint8_t HOME_VIEW = 0;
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

Arduino_GFX *screen = nullptr;
uint8_t currentView = HOME_VIEW;
uint8_t defaultViewId = HOME_VIEW;
uint8_t brightnessIndex = 0;
bool brightnessMode = false;
bool defaultMessageVisible = false;
// Ten sam bufor wystarcza dla każdej cyfry, litery i małej ikony.
uint16_t glyphPixels[CLOCK_CELL_WIDTH * CLOCK_CELL_HEIGHT];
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
uint8_t iconTestIndex = 0;
uint32_t iconShownAt = 0;
bool iconTestPaused = false;
#endif

uint16_t readCharacter(const uint8_t *&cursor)
{
    uint16_t code = *cursor++;
    if ((code & 0xE0) == 0xC0 && *cursor != 0)
    {
        code = ((code & 0x1F) << 6) | (*cursor++ & 0x3F);
    }
    return code;
}

const homeGraphics::Glyph &nextGlyph(const uint8_t *&cursor, const homeGraphics::Font &font)
{
    uint16_t code = readCharacter(cursor);
    // Po literze „z” generator umieszcza symbol stopnia i używane polskie znaki.
    switch (code)
    {
    case 0xB0: code = 123; break;
    case 0x142: code = 124; break;
    case 0x15A: code = 125; break;
    case 0x17A: code = 126; break;
    case 0x15B: code = 127; break;
    case 0x107: code = 128; break;
    }
    if (code < font.first || code > font.last)
    {
        return homeGraphics::SMALL.glyphs['?' - homeGraphics::SMALL.first];
    }
    return font.glyphs[code - font.first];
}

uint16_t blendChannel(int background, int foreground, int coverage)
{
    return (background * (15 - coverage) + foreground * coverage + 7) / 15;
}

void drawGlyph(int16_t x, int16_t baseline, const homeGraphics::Glyph &glyph, uint16_t color)
{
    if (glyph.height == 0)
    {
        return;
    }
    constexpr uint16_t background = uiPalette::BACKGROUND;
    const uint8_t *mask = homeGraphics::COVERAGE + glyph.offset;
    const int count = glyph.width * glyph.height;
    for (int index = 0; index < count; index++)
    {
        // Pierwszy piksel pary zajmuje starsze cztery bity.
        const uint8_t packed = mask[index / 2];
        uint8_t coverage = packed >> 4;
        if (index % 2 != 0)
        {
            coverage = packed & 15;
        }
        const uint16_t red = blendChannel(background >> 11, color >> 11, coverage);
        const uint16_t green = blendChannel((background >> 5) & 63, (color >> 5) & 63, coverage);
        const uint16_t blue = blendChannel(background & 31, color & 31, coverage);
        glyphPixels[index] = (red << 11) | (green << 5) | blue;
    }
    screen->draw16bitRGBBitmap(x, baseline + glyph.top, glyphPixels, glyph.width, glyph.height);
}

int16_t labelWidth(const char *text, const homeGraphics::Font &font = homeGraphics::SMALL)
{
    int16_t width = 0;
    const uint8_t *cursor = reinterpret_cast<const uint8_t *>(text);
    while (*cursor)
    {
        width += nextGlyph(cursor, font).width;
    }
    return width;
}

int16_t drawLabel(int16_t x, int16_t baseline, const char *text, uint16_t color,
                  const homeGraphics::Font &font = homeGraphics::SMALL)
{
    const uint8_t *cursor = reinterpret_cast<const uint8_t *>(text);
    while (*cursor)
    {
        const homeGraphics::Glyph &glyph = nextGlyph(cursor, font);
        drawGlyph(x, baseline, glyph, color);
        x += glyph.width;
    }
    return x;
}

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

void drawIconById(Arduino_GFX &display, int16_t x, int16_t y,
                  weatherIcons::IconId iconId, uint8_t size)
{
    const weatherIcons::IconSet &icon = weatherIcons::ICONS[iconId];
    if (size == 24)
    {
        display.draw16bitRGBBitmap(x, y, icon.small, 24, 24);
    }
    else
    {
        display.draw16bitRGBBitmap(x, y, icon.large, 48, 48);
    }
}

void invalidateRenderedHome()
{
    // Po zmianie widoku zawartość LCD nie odpowiada już pamięci wyrenderowanych znaków.
    memset(displayedClock, 0, sizeof(displayedClock));
    displayedDate[0] = '\0';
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

void drawHome(bool wifiConnected, bool timeSynchronized)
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
    invalidateRenderedHome();
    drawSeparator(*screen, SEPARATOR_X, 10, 56);
    drawClock(timeSynchronized);
    drawGlyph(7, 56, homeGraphics::PIN, uiPalette::SECONDARY);
    drawLabel(20, 66, "Gdynia", uiPalette::PRIMARY);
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

void drawPopupFrame()
{
    screen->fillRect(25, 52, 234, 22, uiPalette::BACKGROUND);
    screen->drawFastHLine(25, 52, 234, uiPalette::SEPARATOR);
    screen->drawFastHLine(25, 73, 234, uiPalette::SEPARATOR);
    drawGlyph(20, 52, homeGraphics::POPUP_LEFT, uiPalette::SEPARATOR);
    drawGlyph(259, 52, homeGraphics::POPUP_RIGHT, uiPalette::SEPARATOR);
}

void drawBrightnessPopup()
{
    drawPopupFrame();
    char brightnessText[24];
    snprintf(brightnessText, sizeof(brightnessText), "Jasność %u%%",
             static_cast<unsigned>(brightnessPercent()));
    drawLabel((screen->width() - labelWidth(brightnessText)) / 2, 65, brightnessText, uiPalette::HIGH_CLOUD);
    screen->fillRect(70, 68, 144, 2, uiPalette::SEPARATOR);
    screen->fillRect(70, 68, 144 * brightnessPercent() / 100, 2, uiPalette::HIGH_CLOUD);
}

void drawDefaultMessage()
{
    drawPopupFrame();
    constexpr const char *MESSAGE = "Ustawiono ekran domyślny";
    drawLabel((screen->width() - labelWidth(MESSAGE)) / 2, 67, MESSAGE, uiPalette::HIGH_CLOUD);
}

#if DEBUG_ICONS
void drawIconTestScreen()
{
    const weatherIcons::IconDescription &description = weatherIcons::DESCRIPTIONS[iconTestIndex];
    const weatherIcons::IconId iconId = static_cast<weatherIcons::IconId>(iconTestIndex);
    screen->fillScreen(uiPalette::BACKGROUND);
    drawIconById(*screen, 4, 14, iconId, 48);
    drawIconById(*screen, 58, 26, iconId, 24);
    drawText(*screen, 91, 10, description.name, 1, uiPalette::PRIMARY, 5);

    char details[40];
    snprintf(details, sizeof(details), "WMO %s", description.codes);
    drawText(*screen, 91, 32, details, 1, uiPalette::SECONDARY);
    snprintf(details, sizeof(details), "Ikona %u/%u | 48 + 24 px",
             static_cast<unsigned>(iconTestIndex + 1),
             static_cast<unsigned>(weatherIcons::ICON_COUNT));
    drawText(*screen, 91, 48, details, 1, uiPalette::HIGH_CLOUD);
    if (iconTestPaused)
    {
        drawText(*screen, 91, 63, "Pauza", 1, uiPalette::SUN);
    }

    iconShownAt = millis();
    Serial.print("[ICONS] ");
    Serial.print(iconTestIndex + 1);
    Serial.print('/');
    Serial.print(weatherIcons::ICON_COUNT);
    Serial.print(" WMO=");
    Serial.print(description.codes);
    Serial.print(' ');
    Serial.println(description.name);
}

void advanceIconTest()
{
    iconTestIndex = (iconTestIndex + 1) % weatherIcons::ICON_COUNT;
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
    const uint8_t *cursor = reinterpret_cast<const uint8_t *>(text);
    while (*cursor)
    {
        const uint16_t code = readCharacter(cursor);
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
                     uint8_t weatherCode, bool isDay, uint8_t size)
{
    weatherIcons::IconId iconId = weatherIcons::NOT_AVAILABLE;
    if (weatherCode == 0)
    {
        if (isDay)
        {
            iconId = weatherIcons::CLEAR_DAY;
        }
        else
        {
            iconId = weatherIcons::CLEAR_NIGHT;
        }
    }
    else if (weatherCode == 1)
    {
        if (isDay)
        {
            iconId = weatherIcons::MOSTLY_CLEAR_DAY;
        }
        else
        {
            iconId = weatherIcons::MOSTLY_CLEAR_NIGHT;
        }
    }
    else if (weatherCode == 2)
    {
        if (isDay)
        {
            iconId = weatherIcons::PARTLY_CLOUDY_DAY;
        }
        else
        {
            iconId = weatherIcons::PARTLY_CLOUDY_NIGHT;
        }
    }
    else if (weatherCode == 3)
    {
        iconId = weatherIcons::OVERCAST;
    }
    else if (weatherCode == 45)
    {
        iconId = weatherIcons::FOG;
    }
    else if (weatherCode == 48)
    {
        iconId = weatherIcons::EXTREME_FOG;
    }
    else
    {
        switch (weatherCode)
        {
        case 51:
            iconId = weatherIcons::DRIZZLE;
            break;
        case 53:
            iconId = weatherIcons::OVERCAST_DRIZZLE;
            break;
        case 55:
            iconId = weatherIcons::EXTREME_DRIZZLE;
            break;
        case 56:
            iconId = weatherIcons::SLEET;
            break;
        case 57:
        case 66:
            iconId = weatherIcons::OVERCAST_SLEET;
            break;
        case 67:
            iconId = weatherIcons::EXTREME_SLEET;
            break;
        case 61:
            iconId = weatherIcons::RAIN;
            break;
        case 63:
            iconId = weatherIcons::OVERCAST_RAIN;
            break;
        case 65:
            iconId = weatherIcons::EXTREME_RAIN;
            break;
        case 71:
            iconId = weatherIcons::SNOW;
            break;
        case 73:
            iconId = weatherIcons::OVERCAST_SNOW;
            break;
        case 75:
            iconId = weatherIcons::EXTREME_SNOW;
            break;
        case 77:
            iconId = weatherIcons::SNOWFLAKE;
            break;
        case 80:
        case 81:
            if (isDay)
            {
                iconId = weatherIcons::PARTLY_CLOUDY_DAY_RAIN;
            }
            else
            {
                iconId = weatherIcons::PARTLY_CLOUDY_NIGHT_RAIN;
            }
            break;
        case 82:
            if (isDay)
            {
                iconId = weatherIcons::EXTREME_DAY_RAIN;
            }
            else
            {
                iconId = weatherIcons::EXTREME_NIGHT_RAIN;
            }
            break;
        case 85:
            if (isDay)
            {
                iconId = weatherIcons::PARTLY_CLOUDY_DAY_SNOW;
            }
            else
            {
                iconId = weatherIcons::PARTLY_CLOUDY_NIGHT_SNOW;
            }
            break;
        case 86:
            if (isDay)
            {
                iconId = weatherIcons::EXTREME_DAY_SNOW;
            }
            else
            {
                iconId = weatherIcons::EXTREME_NIGHT_SNOW;
            }
            break;
        case 95:
            iconId = weatherIcons::THUNDERSTORMS;
            break;
        case 97:
            iconId = weatherIcons::EXTREME_THUNDERSTORMS;
            break;
        case 96:
            iconId = weatherIcons::THUNDERSTORMS_HAIL;
            break;
        case 99:
            iconId = weatherIcons::EXTREME_THUNDERSTORMS_HAIL;
            break;
        default:
            break;
        }
    }
    drawIconById(display, x, y, iconId, size);
}

void begin(Arduino_GFX &display)
{
    screen = &display;
    currentView = defaultViewId;
    screen->setTextWrap(false);
    lastInteractionAt = millis();
#if DEBUG_ICONS
    drawIconTestScreen();
#elif DEBUG_HOME
    drawHome(true, true);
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
    if (defaultMessageVisible)
    {
        return;
    }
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
    if (defaultMessageVisible)
    {
        if (millis() - defaultMessageStartedAt >= uiConfig::DEFAULT_SCREEN_MESSAGE_MS)
        {
            defaultMessageVisible = false;
            drawIconTestScreen();
        }
        return;
    }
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
            drawBrightnessPopup();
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
        drawBrightnessPopup();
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

#if !DEBUG_HOME
    const time_t minute = timeSynchronized ? homeTime() / 60 : -1;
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
    return false;
}

uint8_t brightnessPercent()
{
    return uiConfig::BRIGHTNESS_LEVELS[brightnessIndex];
}
}
