#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

void details(bool full)
{
    if (full)
    {
        constexpr const char *labels[] = {"Wilgotność", "Ciśn. MSL", "Wschód", "Zachód"};
        for (int i = 0; i < 4; i++)
        {
            if (i > 0)
            {
                drawSeparator(*screen, 71 * i, 8, 60);
            }
            center(35 + i * 71, 38, labels[i], uiPalette::CLOUD, CAPTION);
        }
        drawGlyph(28, 5, RAIN, COLD);
        drawGlyph(97, 5, BAROMETER, MID_CLOUD);
        drawGlyph(167, 5, SUNRISE, uiPalette::SUN);
        drawGlyph(238, 5, SUNSET, WARM);
    }
    else
    {
        for (int i = 0; i < 4; i++)
        {
            screen->fillRect(71 * i + 1, 43, 70, 27, BACKGROUND);
        }
    }

    weatherManager::CurrentWeather weather = {};
    char humidity[5] = "--";
    char pressure[6] = "--";
    char rise[6] = "--:--";
    char set[6] = "--:--";
    if (weatherManager::getCurrent(weather))
    {
        snprintf(humidity, sizeof(humidity), "%u", unsigned(weather.humidity));
        if (weather.pressureMsl > 0)
        {
            snprintf(pressure, sizeof(pressure), "%.0f", weather.pressureMsl);
        }
        tm local;
        localtime_r(&weather.sunrise, &local);
        strftime(rise, sizeof(rise), "%H:%M", &local);
        localtime_r(&weather.sunset, &local);
        strftime(set, sizeof(set), "%H:%M", &local);
    }
    const int end = drawLabel(35 - (labelWidth(humidity, VALUE) + 12) / 2, 63, humidity, PRIMARY, VALUE);
    drawLabel(end + 2, 63, "%", uiPalette::CLOUD);
    const int pressureX = 106 - (labelWidth(pressure, VALUE) + labelWidth("hPa", CAPTION) + 2) / 2;
    const int unitX = drawLabel(pressureX, 63, pressure, PRIMARY, VALUE);
    drawLabel(unitX + 2, 63, "hPa", uiPalette::CLOUD, CAPTION);
    center(177, 63, rise, PRIMARY, VALUE);
    center(248, 63, set, PRIMARY, VALUE);
}
}
}
