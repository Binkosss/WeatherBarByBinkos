#include <cassert>
#include "configs/ui_config.h"
#include "gui.h"
#include "screens/forecast.h"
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

HourlyForecast hours[HOURLY_COUNT];
DailyForecast days[DAILY_COUNT];

const HourlyForecast *getHourly(size_t index)
{
    if (available && index < HOURLY_COUNT)
    {
        return &hours[index];
    }
    return nullptr;
}

const DailyForecast *getDaily(size_t index)
{
    if (available && index < DAILY_COUNT)
    {
        return &days[index];
    }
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
void prepareForecast()
{
    using namespace weatherManager;
    constexpr float temperatures[] = {
        0.1f, 0.1f, 0, -0.2f, -0.4f, -0.7f, -1.1f, -1.5f,
        -1.7f, -1.8f, -1.8f, -1.7f, -1.6f, -1.5f, -1.8f, -2.3f,
        -2.6f, -2.9f, -2.4f, -1.5f, -0.6f, -0.2f, 0, 0.2f
    };
    constexpr uint8_t codes[] = {3, 3, 2, 1, 0, 0};
    constexpr uint8_t rain[] = {0, 5, 5, 0, 0, 0, 10, 25, 50, 70, 55, 40,
                                30, 20, 10, 5, 0, 0, 0, 10, 15, 5, 0, 0};
    constexpr uint8_t dailyCodes[] = {3, 2, 1, 71, 61};
    constexpr float lows[] = {-1.7f, -5.2f, -5.2f, -3.4f, 1.3f};
    constexpr float highs[] = {0.2f, -1.3f, -0.1f, 1.3f, 4.7f};
    tm local;
    localtime_r(&previewTime, &local);
    const int date = local.tm_mday;
    const time_t start = localTimestamp(local.tm_hour, 0, date);
    sample.pressureMsl = 1017.2f;
    sample.windDirection = 288;
    float shift = sample.temperature - 0.2f;
    for (int i = 0; i < HOURLY_COUNT; i++)
    {
        const int j = (i + 23) % 24;
        HourlyForecast &record = hours[i];
        record.time = start + i * 3600;
        localtime_r(&record.time, &local);
        record.isDay = local.tm_hour >= 8 && local.tm_hour < 16;
        record.temperature = temperatures[j] + shift;
        record.weatherCode = codes[j % 6];
        record.precipitationProbability = rain[j];
        record.windSpeed = sample.windSpeed * (1 + 0.2f * sinf(j * 0.64f) - 0.08f * cosf(j * 0.39f));
        record.cloudHigh = 8 + int(84 * powf(0.5f + 0.5f * cosf((j - 4) * 0.39f), 3));
        record.cloudMid = 13 + int(76 * powf(0.5f + 0.5f * cosf((j - 3) * 0.39f), 2));
        record.cloudLow = 9 + int(87 * (0.5f + 0.5f * sinf(j * 0.19f)));
        if (sample.weatherCode == 71)
        {
            record.temperature = sample.temperature;
            record.weatherCode = 71;
            record.precipitationProbability = 100;
        }
        if (stale)
        {
            record.cloudHigh = CLOUD_UNKNOWN;
            record.cloudMid = 0;
            record.cloudLow = 100;
            record.windSpeed = -1;
            sample.pressureMsl = 0;
        }
    }
    for (int i = 0; i < DAILY_COUNT; i++)
    {
        days[i] = {localTimestamp(0, 0, date + i), lows[i] + shift, highs[i] + shift,
                   dailyCodes[i], localTimestamp(7, 51, date + i), localTimestamp(15, 28, date + i)};
    }
}

void checkTimeWindow()
{
    using namespace gui::forecast;
    const time_t hour = previewTime / 3600;
    setHour(hour);
    assert(at(0) == &weatherManager::hours[1]);
    assert(at(23) == &weatherManager::hours[24]);
    assert(day(0) == &weatherManager::days[0]);
    setHour(hour + 1);
    assert(at(0) == &weatherManager::hours[2]);
    assert(at(23) == &weatherManager::hours[25]);
    setHour(hour + 24);
    assert(at(0) == &weatherManager::hours[25] && !at(1));
    assert(day(0) == &weatherManager::days[1] && !day(4));
    setHour(hour + 25);
    assert(!at(0));
    setHour(hour);
}

void checkRestore(uint16_t *frame)
{
    uint16_t before[284 * 76];
    memcpy(before, frame, sizeof(before));
    gui::showDefaultViewSaved();
    previewMillis += uiConfig::DEFAULT_SCREEN_MESSAGE_MS;
    gui::update(true, true);
    assert(memcmp(before, frame, sizeof(before)) == 0);
}

void checkHome(uint16_t *frame)
{
    using buttonManager::Gesture;
    // A minute change must preserve the rest of the screen.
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

    gui::handleGesture(Gesture::SingleTap);
    previewMillis += uiConfig::HOME_TIMEOUT_MS;
    gui::update(true, true);
    assert(memcmp(before, frame, sizeof(before)) == 0);
    for (int i = 1; i <= 8; i++)
    {
        gui::handleGesture(Gesture::SingleTap);
        gui::handleGesture(Gesture::SetDefaultHold);
        assert(gui::defaultView() == i % 8);
        checkRestore(frame);
    }
    assert(memcmp(before, frame, sizeof(before)) == 0);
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
        prepareForecast();
        checkTimeWindow();
        gui::update(true, true);
        fwrite(display.getFramebuffer(), 2, pixels, output);
        if (strcmp(argv[1], "home") != 0)
        {
            checkRestore(display.getFramebuffer());
        }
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
