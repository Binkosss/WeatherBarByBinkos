#include <cassert>
#include "Configs/ui_config.h"
#include "gui.h"
#include "weather_manager.h"

uint32_t previewMillis = 0;
time_t previewTime;
weatherManager::CurrentWeather sample = {};
bool available = false;
bool stale = false;
uint32_t version = 0;

namespace weatherManager
{
bool getCurrent(CurrentWeather &weather)
{
    weather = sample;
    return available;
}

// Sceny Pogody nie dostarczają prognoz.
const HourlyForecast *getHourly(size_t)
{
    return nullptr;
}

const DailyForecast *getDaily(size_t)
{
    return nullptr;
}

bool isStale()
{
    return stale;
}

uint32_t revision()
{
    return version;
}
}

namespace buttonManager
{
bool isPressed()
{
    return false;
}

void setBrightnessMode(bool)
{
}
}

time_t localTimestamp(int hour, int minute, int day = 12)
{
    tm date = {};
    date.tm_year = 2026 - 1900;
    date.tm_mon = 11;
    date.tm_mday = day;
    date.tm_hour = hour;
    date.tm_min = minute;
    date.tm_isdst = -1;
    return mktime(&date);
}

#if DEBUG_ICONS
void checkIcons(uint16_t *frame)
{
    using buttonManager::Gesture;
    uint16_t before[284 * 76];
    memcpy(before, frame, sizeof(before));
    gui::handleIconTestGesture(Gesture::BrightnessHold);
    assert(memcmp(before, frame, sizeof(before)) != 0);
    memcpy(before, frame, sizeof(before));
    previewMillis += 3000;
    gui::updateIconTest();
    assert(memcmp(before, frame, sizeof(before)) == 0);
    gui::handleIconTestGesture(Gesture::SingleTap);
    assert(memcmp(before, frame, sizeof(before)) != 0);
    gui::handleIconTestGesture(Gesture::BrightnessHold);
    memcpy(before, frame, sizeof(before));
    previewMillis += 3000;
    gui::updateIconTest();
    assert(memcmp(before, frame, sizeof(before)) != 0);
}
#elif !DEBUG_HOME
void checkHome(uint16_t *frame)
{
    using buttonManager::Gesture;
    // Zmiana minuty nie może wyczyścić reszty ekranu.
    uint16_t before[284 * 76];
    memcpy(before, frame, sizeof(before));
    frame[0] ^= 1;
    previewTime -= 60;
    gui::update(true, true);
    assert(frame[0] != before[0]);
    frame[0] = before[0];
    assert(memcmp(before, frame, sizeof(before)) != 0);
    previewTime += 60;
    gui::update(true, true);
    assert(memcmp(before, frame, sizeof(before)) == 0);

    gui::setDefaultView(255);
    assert(gui::defaultView() == 0 && !gui::isScreenAvailable(255));
    gui::handleGesture(Gesture::SetDefaultHold);
    gui::showDefaultViewSaved();
    previewMillis += uiConfig::DEFAULT_SCREEN_MESSAGE_MS - 1;
    gui::update(true, true);
    assert(memcmp(before, frame, sizeof(before)) != 0);
    previewMillis++;
    gui::update(true, true);
    assert(memcmp(before, frame, sizeof(before)) == 0);

    gui::setBrightnessPercent(75);
    gui::handleGesture(Gesture::BrightnessHold);
    assert(memcmp(before, frame, sizeof(before)) != 0);
    previewMillis += 500;
    gui::handleGesture(Gesture::SingleTap);
    assert(gui::brightnessPercent() == 100);
    previewMillis += uiConfig::BRIGHTNESS_TIMEOUT_MS - 1;
    gui::update(true, true);
    assert(memcmp(before, frame, sizeof(before)) != 0);
    previewMillis++;
    const bool saveBrightness = gui::update(true, true);
    assert(saveBrightness && memcmp(before, frame, sizeof(before)) == 0);
}
#endif

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return 1;
    }
#if !DEBUG_ICONS
    if (!gui::selectPreviewScreen(argv[1]))
    {
        fprintf(stderr, "Nieznany ekran: %s\n", argv[1]);
        return 2;
    }
#endif
    Arduino_Canvas display(284, 76, nullptr);
    if (!display.begin() || !display.getFramebuffer())
    {
        return 1;
    }
    gui::begin(display);
#if DEBUG_HOME
    gui::update(true, true);
#endif
    const size_t pixels = display.width() * display.height();
#if DEBUG_HOME
    const char *path = "debug.rgb565";
#elif DEBUG_ICONS
    const char *path = "icons.rgb565";
#else
    const char *path = "home.rgb565";
    if (strcmp(argv[1], "home") != 0)
    {
        path = "screen.rgb565";
    }
#endif
    FILE *output = fopen(path, "wb");
    if (!output)
    {
        return 1;
    }
    fwrite(display.getFramebuffer(), 2, pixels, output);
#if !DEBUG_HOME && !DEBUG_ICONS
    gui::update(true, false);
    fwrite(display.getFramebuffer(), 2, pixels, output);
    available = true;
    const time_t sunrise = localTimestamp(7, 51);
    const time_t sunset = localTimestamp(15, 28);
    struct Scene
    {
        time_t now;
        weatherManager::CurrentWeather weather;
    };
    const Scene scenes[] = {
        {localTimestamp(13, 32), {0.2f, -5.2f, 80, 2, 19.7f, sunrise, sunset}},
        {localTimestamp(13, 32, 13), {0.2f, -6.4f, 80, 2, 19.7f, localTimestamp(7, 51, 13), localTimestamp(15, 28, 13)}},
        {localTimestamp(20, 53), {-1.7f, -4.9f, 84, 2, 12.0f, sunrise, sunset}},
        {localTimestamp(7, 12), {-25.8f, -31.2f, 92, 71, 8.0f, sunrise, sunset}},
        {localTimestamp(15, 48), {35.9f, 39.1f, 46, 0, 5.8f, sunrise, localTimestamp(20, 0)}},
        {localTimestamp(12, 8), {2.7f, -3.1f, 100, 63, 125.5f, sunrise, sunset}},
        {localTimestamp(23, 59, 16), {-99.9f, -100.0f, 0, 255, 999.9f, sunrise, sunset}}
    };
    for (const Scene &scene : scenes)
    {
        previewTime = scene.now;
        sample = scene.weather;
        version++;
        stale = sample.weatherCode == 255;
        gui::update(true, true);
        fwrite(display.getFramebuffer(), 2, pixels, output);
    }
#endif
    const bool failed = ferror(output);
#if DEBUG_ICONS
    checkIcons(display.getFramebuffer());
#elif !DEBUG_HOME
    if (strcmp(argv[1], "home") == 0)
    {
        checkHome(display.getFramebuffer());
    }
#endif
    return fclose(output) != 0 || failed;
}
