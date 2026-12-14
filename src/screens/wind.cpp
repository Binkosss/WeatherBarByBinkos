#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

void wind(bool full)
{
    constexpr const char *DIRECTIONS[] = {
        "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
        "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"
    };
    if (full)
    {
        drawGlyph(7, 6, BREEZE, uiPalette::WIND);
        drawLabel(34, 18, "Wiatr", PRIMARY);
    }
    else
    {
        screen->fillRect(1, 23, 79, 49, BACKGROUND);
    }
    weatherManager::CurrentWeather weather = {};
    char speed[12] = "--";
    char direction[16] = "--";
    if (weatherManager::getCurrent(weather))
    {
        snprintf(speed, sizeof(speed), "%.1f", weather.windSpeed);
        if (labelWidth(speed, VALUE) > 50)
        {
            snprintf(speed, sizeof(speed), "%.0f", weather.windSpeed);
        }
        const int angle = weather.windDirection;
        snprintf(direction, sizeof(direction), "%d° %s", angle, DIRECTIONS[((angle * 16 + 180) / 360) % 16]);
    }
    const int start = 41 - (labelWidth(speed, VALUE) + 26) / 2;
    const int end = drawLabel(start, 45, speed, PRIMARY, VALUE);
    drawGlyph(end + 3, 45, KMH, uiPalette::CLOUD);
    center(41, 65, direction, uiPalette::WIND);

    float values[HOURS];
    float peak = 0;
    for (int i = 0; i < HOURS; i++)
    {
        const auto *record = at(i);
        values[i] = NAN;
        if (record && record->windSpeed >= 0)
        {
            values[i] = record->windSpeed;
            peak = fmaxf(peak, values[i]);
        }
    }
    float interval = fmaxf(1, ceilf(peak / 4));
    if (interval > 5)
    {
        interval = 5 * ceilf(interval / 5);
    }
    drawChart(Chart::Wind, values, 0, 4 * interval);
}
}
}
