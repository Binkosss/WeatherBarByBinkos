#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

void precipitation(bool full)
{
    if (full)
    {
        drawGlyph(5, 9, RAIN, COLD);
        drawLabel(25, 16, "Opady", PRIMARY);
        drawLabel(25, 30, "24 h", SECONDARY, CAPTION);
        drawLabel(6, 58, "Maks", uiPalette::CLOUD, CAPTION);
    }
    else
    {
        screen->fillRect(31, 37, 48, 30, BACKGROUND);
    }
    float values[HOURS];
    int peak = -1;
    for (int i = 0; i < HOURS; i++)
    {
        const auto *record = at(i);
        values[i] = NAN;
        if (record)
        {
            values[i] = record->precipitationProbability;
            if (record->precipitationProbability > peak)
            {
                peak = record->precipitationProbability;
            }
        }
    }
    char label[6] = "--";
    if (peak >= 0)
    {
        snprintf(label, sizeof(label), "%d%%", peak);
    }
    drawLabel(36, 58, label, COLD);
    drawChart(Chart::Rain, values, 0, 100);
}
}
}
