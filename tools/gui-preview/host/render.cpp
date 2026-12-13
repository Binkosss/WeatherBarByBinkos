#include "gui.h"
#include "weather_manager.h"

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

int main()
{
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
#else
    const char *path = "home.rgb565";
#endif
    FILE *output = fopen(path, "wb");
    if (!output)
    {
        return 1;
    }
    fwrite(display.getFramebuffer(), 2, pixels, output);
#if !DEBUG_HOME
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
    return fclose(output) != 0 || failed;
}
