#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

void daily(bool full)
{
    constexpr const char *DAYS[] = {"Nd", "Pn", "Wt", "Śr", "Czw", "Pt", "Sob"};
    for (int i = 0; i < weatherManager::DAILY_COUNT; i++)
    {
        const int left = i * 284 / weatherManager::DAILY_COUNT;
        const int right = (i + 1) * 284 / weatherManager::DAILY_COUNT;
        const int x = (left + right) / 2;
        if (full && i > 0)
        {
            drawSeparator(*screen, left, 7, 62);
        }
        if (!full)
        {
            screen->fillRect(left + 1, 3, right - left - 1, 69, BACKGROUND);
        }
        const auto *record = day(i);
        char label[16] = "--";
        char low[12] = "--";
        char high[12] = "--";
        uint8_t code = 255;
        if (record)
        {
            tm date;
            const time_t noon = record->date + 12 * 3600;
            localtime_r(&noon, &date);
            snprintf(label, sizeof(label), "%s %02d.%02d", DAYS[date.tm_wday], date.tm_mday, date.tm_mon + 1);
            code = record->weatherCode;
            snprintf(low, sizeof(low), "%.1f", record->minimumTemperature);
            snprintf(high, sizeof(high), "%.1f°", record->maximumTemperature);
            if (labelWidth(low, TIMES) + labelWidth(high, CAPTION) > 46)
            {
                snprintf(low, sizeof(low), "%.0f", record->minimumTemperature);
                snprintf(high, sizeof(high), "%.0f°", record->maximumTemperature);
            }
            if (labelWidth(low, TIMES) + labelWidth(high, CAPTION) > 46)
            {
                snprintf(high, sizeof(high), "%.0f", record->maximumTemperature);
            }
        }
        center(x, 15, label, PRIMARY, CAPTION);
        drawWeatherIcon(*screen, x - 12, 23, code, true, 24);
        int start = x - (labelWidth(low, TIMES) + 7 + labelWidth(high, CAPTION)) / 2;
        start = drawLabel(start, 65, low, COLD, TIMES);
        drawLabel(start + 1, 65, "/", SECONDARY, CAPTION);
        drawLabel(start + 7, 65, high, WARM, CAPTION);
    }
}
}
}
