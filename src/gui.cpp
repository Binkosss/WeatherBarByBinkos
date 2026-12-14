#include <Arduino.h>
#include <string.h>

#include "gui.h"
#include "gui_common.h"
#include "screens/home.h"
#include "screens/forecast.h"
#include "weather_manager.h"
#include "Configs/ui_config.h"

namespace gui
{
namespace
{
struct Screen
{
    ScreenId id;
    const char *name;
    void (*render)(bool full);
};

void renderHome(bool full);

constexpr Screen SCREENS[] = {
    {ScreenId::Home, "home", renderHome},
    {ScreenId::Hourly, "hourly", forecast::hourly},
    {ScreenId::Temperature, "temperature", forecast::temperature},
    {ScreenId::Precipitation, "precipitation", forecast::precipitation},
    {ScreenId::Clouds, "clouds", forecast::clouds},
    {ScreenId::Daily, "daily", forecast::daily},
    {ScreenId::Wind, "wind", forecast::wind},
    {ScreenId::Details, "details", forecast::details}
};
constexpr uint8_t SCREEN_COUNT = sizeof(SCREENS) / sizeof(SCREENS[0]);

uint8_t currentIndex = 0;
uint8_t defaultIndex = 0;
bool connected = false;
bool synchronizedTime = false;
uint8_t brightnessIndex = 0;
bool brightnessMode = false;
bool defaultMessageVisible = false;
uint32_t brightnessLastInteractionAt = 0;
uint32_t defaultMessageStartedAt = 0;
uint32_t lastInteractionAt = 0;

#if DEBUG_ICONS
constexpr uint32_t ICON_TEST_INTERVAL_MS = 3000;
uint8_t iconTestIndex = 0;
uint32_t iconShownAt = 0;
bool iconTestPaused = false;
#endif

uint8_t screenIndex(ScreenId id)
{
    for (uint8_t index = 0; index < SCREEN_COUNT; index++)
    {
        if (SCREENS[index].id == id)
        {
            return index;
        }
    }
    return SCREEN_COUNT;
}

void renderHome(bool full)
{
    if (full)
    {
        home::invalidate();
        home::draw(connected, synchronizedTime);
    }
    else
    {
        home::update(connected, synchronizedTime);
    }
}

void drawActive(bool full = true)
{
    const Screen &active = SCREENS[currentIndex];
    if (active.id == ScreenId::Home)
    {
        active.render(full);
        return;
    }

    // Widoki prognozy mają wspólny cykl odświeżania. Cache dotyczy tylko aktywnego.
    static uint32_t lastRevision = 0;
    static time_t lastHour = 0;
    static bool lastStale = false;
    const uint32_t revision = weatherManager::revision();
    const bool stale = weatherManager::isStale();
    time_t hour = 0;
    if (synchronizedTime)
    {
        hour = time(nullptr) / 3600;
    }
    if (!full && lastRevision == revision && lastHour == hour && lastStale == stale)
    {
        return;
    }
    if (full)
    {
        screen->fillScreen(uiPalette::BACKGROUND);
    }
    forecast::setHour(hour);
    active.render(full);
    if (stale || lastStale)
    {
        uint16_t color = uiPalette::BACKGROUND;
        if (stale)
        {
            color = uiPalette::WARM;
        }
        screen->drawFastHLine(4, 74, 276, color);
    }
    lastStale = stale;
    lastHour = hour;
    lastRevision = revision;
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

bool isScreenAvailable(uint8_t viewId)
{
    return screenIndex(static_cast<ScreenId>(viewId)) < SCREEN_COUNT;
}

#ifndef ARDUINO
bool selectPreviewScreen(const char *name)
{
    for (uint8_t index = 0; index < SCREEN_COUNT; index++)
    {
        if (strcmp(SCREENS[index].name, name) == 0)
        {
            defaultIndex = index;
            return true;
        }
    }
    return false;
}
#endif

void begin(Arduino_GFX &display)
{
    screen = &display;
    currentIndex = defaultIndex;
    connected = DEBUG_HOME;
    synchronizedTime = DEBUG_HOME;
    screen->setTextWrap(false);
    lastInteractionAt = millis();
#if DEBUG_ICONS
    drawIconTestScreen();
#else
#if DEBUG_HOME
    defaultIndex = screenIndex(ScreenId::Home);
    currentIndex = defaultIndex;
#endif
    drawActive();
#if DEBUG_GUI && !DEBUG_HOME
    Serial.println(SCREENS[currentIndex].name);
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
    defaultIndex = screenIndex(static_cast<ScreenId>(viewId));
    if (defaultIndex == SCREEN_COUNT)
    {
        defaultIndex = screenIndex(ScreenId::Home);
    }
}

uint8_t defaultView()
{
    return static_cast<uint8_t>(SCREENS[defaultIndex].id);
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
#if !DEBUG_HOME
        const uint8_t nextIndex = (currentIndex + 1) % SCREEN_COUNT;
        if (nextIndex != currentIndex)
        {
            currentIndex = nextIndex;
            defaultMessageVisible = false;
            drawActive();
        }
#endif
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
        defaultIndex = currentIndex;
    }

    return false;
}

bool update(bool wifiConnected, bool timeSynchronized)
{
    connected = wifiConnected;
    synchronizedTime = timeSynchronized;
    const uint32_t now = millis();
    if (brightnessMode)
    {
        if (!buttonManager::isPressed() &&
            now - brightnessLastInteractionAt >= uiConfig::BRIGHTNESS_TIMEOUT_MS)
        {
            brightnessMode = false;
            buttonManager::setBrightnessMode(false);
            lastInteractionAt = now;
            drawActive();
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
            drawActive();
        }
        else
        {
            return false;
        }
    }

    if (currentIndex != defaultIndex &&
        now - lastInteractionAt >= uiConfig::HOME_TIMEOUT_MS)
    {
        currentIndex = defaultIndex;
        drawActive();
    }

    drawActive(false);
    return false;
}

uint8_t brightnessPercent()
{
    return uiConfig::BRIGHTNESS_LEVELS[brightnessIndex];
}
}
