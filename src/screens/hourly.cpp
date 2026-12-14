#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

void hourly(bool full)
{
    for (int i = 0; i < 6; i++)
    {
        const int left = i * 284 / 6;
        const int right = (i + 1) * 284 / 6;
        const int x = (left + right) / 2;
        if (full && i > 0)
        {
            drawSeparator(*screen, left, 7, 62);
        }
        if (!full)
        {
            screen->fillRect(left + 1, 2, right - left - 1, 71, BACKGROUND);
        }
        char label[12] = "--:--";
        char degrees[16] = "--";
        char chance[6] = "--";
        const auto *record = at(i);
        if (record)
        {
            tm date;
            localtime_r(&record->time, &date);
            strftime(label, sizeof(label), "%H:%M", &date);
            drawWeatherIcon(*screen, x - 12, 16, record->weatherCode, record->isDay, 24);
            snprintf(degrees, sizeof(degrees), "%.1f°C", record->temperature);
            if (labelWidth(degrees) > 43)
            {
                snprintf(degrees, sizeof(degrees), "%.0f°", record->temperature);
            }
            snprintf(chance, sizeof(chance), "%u%%", unsigned(record->precipitationProbability));
        }
        else
        {
            drawWeatherIcon(*screen, x - 12, 16, 255, true, 24);
        }
        center(x, 13, label, uiPalette::CLOUD);
        center(x, 53, degrees, PRIMARY);
        const int start = x - (labelWidth(chance, CAPTION) + 12) / 2;
        drawGlyph(start, 59, DROP, COLD);
        drawLabel(start + 12, 69, chance, uiPalette::CLOUD, CAPTION);
    }
}
}
}
