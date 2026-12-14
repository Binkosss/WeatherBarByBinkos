#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

void temperature(bool full)
{
    if (full)
    {
        drawGlyph(4, 8, THERMOMETER, COLD);
        drawLabel(20, 15, "Temperatura", PRIMARY, CAPTION);
        drawLabel(20, 28, "24 h", SECONDARY, CAPTION);
        drawLabel(5, 49, "Min", uiPalette::CLOUD, CAPTION);
        drawLabel(5, 66, "Maks", uiPalette::CLOUD, CAPTION);
    }
    else
    {
        screen->fillRect(31, 35, 49, 36, BACKGROUND);
    }
    float values[HOURS];
    float low = INFINITY;
    float high = -INFINITY;
    for (int i = 0; i < HOURS; i++)
    {
        const auto *record = at(i);
        values[i] = NAN;
        if (record)
        {
            values[i] = record->temperature;
            low = fminf(low, values[i]);
            high = fmaxf(high, values[i]);
        }
    }
    char minimum[16] = "--";
    char maximum[16] = "--";
    if (isfinite(low))
    {
        snprintf(minimum, sizeof(minimum), "%.1f°C", low);
        snprintf(maximum, sizeof(maximum), "%.1f°C", high);
    }
    else
    {
        low = -2;
        high = 2;
    }
    drawLabel(76 - labelWidth(minimum, CAPTION), 49, minimum, COLD, CAPTION);
    drawLabel(76 - labelWidth(maximum, CAPTION), 66, maximum, WARM, CAPTION);

    int interval = int(fmaxf(1, ceilf((high - low) / 4)));
    while (floorf(low / interval) + 4 < ceilf(high / interval))
    {
        interval++;
    }
    float base = floorf(low / interval) * interval;
    if (high == low)
    {
        base = roundf(low) - 2;
    }
    else if (high <= base + 2 * interval)
    {
        base -= interval;
    }
    drawChart(Chart::Temperature, values, base, base + 4 * interval);
}
}
}
