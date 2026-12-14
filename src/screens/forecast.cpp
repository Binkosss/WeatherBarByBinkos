#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
namespace
{
int firstHour;
int firstDay;
}

void setHour(time_t hour)
{
    firstHour = weatherManager::HOURLY_COUNT;
    firstDay = weatherManager::DAILY_COUNT;
    if (hour == 0)
    {
        return;
    }
    const time_t now = hour * 3600;
    for (int i = 0; i < weatherManager::HOURLY_COUNT; i++)
    {
        const auto *record = weatherManager::getHourly(i);
        if (!record)
        {
            break;
        }
        if (record->time == now + 3600)
        {
            firstHour = i;
            break;
        }
    }
    tm today;
    localtime_r(&now, &today);
    for (int i = 0; i < weatherManager::DAILY_COUNT; i++)
    {
        const auto *record = weatherManager::getDaily(i);
        if (!record)
        {
            break;
        }
        // Use noon to stay on the same local date across daylight saving changes.
        const time_t noon = record->date + 12 * 3600;
        tm date;
        localtime_r(&noon, &date);
        if (date.tm_year == today.tm_year && date.tm_yday == today.tm_yday)
        {
            firstDay = i;
            break;
        }
    }
}

const weatherManager::HourlyForecast *at(int index)
{
    return weatherManager::getHourly(firstHour + index);
}

const weatherManager::DailyForecast *day(int index)
{
    return weatherManager::getDaily(firstDay + index);
}

void center(int x, int baseline, const char *text, uint16_t color, const homeGraphics::Font &font)
{
    drawLabel(x - labelWidth(text, font) / 2, baseline, text, color, font);
}

void timeAxis()
{
    screen->fillRect(PLOT_X - 4, 59, STEP * HOURS + 8, 14, uiPalette::BACKGROUND);
    for (int i = 0; i < HOURS; i += 3)
    {
        char label[3] = "--";
        const auto *record = at(i);
        if (record)
        {
            tm date;
            localtime_r(&record->time, &date);
            strftime(label, sizeof(label), "%H", &date);
        }
        center(PLOT_X + STEP * i + STEP / 2, 70, label, uiPalette::SECONDARY, homeGraphics::CAPTION);
    }
}

uint16_t mixColor(uint16_t from, uint16_t to, int percent)
{
    const int inverse = 100 - percent;
    const int red = ((from >> 11) * inverse + (to >> 11) * percent + 50) / 100;
    const int green = (((from >> 5) & 63) * inverse + ((to >> 5) & 63) * percent + 50) / 100;
    const int blue = ((from & 31) * inverse + (to & 31) * percent + 50) / 100;
    return (red << 11) | (green << 5) | blue;
}
}
}
