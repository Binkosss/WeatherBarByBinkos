#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

void clouds(bool full)
{
    constexpr uint16_t colors[] = {HIGH_CLOUD, MID_CLOUD, LOW_CLOUD};
    constexpr const char *labels[] = {"Wysokie", "Średnie", "Niskie"};
    if (full)
    {
        drawGlyph(12, 9, homeGraphics::CLOUD, uiPalette::CLOUD);
        center(22, 38, "Chmury", PRIMARY, CAPTION);
        center(22, 53, "24 h", SECONDARY, CAPTION);
    }
    for (int layer = 0; layer < 3; layer++)
    {
        const int y = 5 + layer * 18;
        if (full)
        {
            screen->fillRoundRect(51, y + 4, 6, 6, 1, colors[layer]);
            drawLabel(62, y + 11, labels[layer], PRIMARY, CAPTION);
        }
        for (int i = 0; i < HOURS; i++)
        {
            const auto *record = at(i);
            uint8_t amount = weatherManager::CLOUD_UNKNOWN;
            if (record)
            {
                const uint8_t levels[] = {record->cloudHigh, record->cloudMid, record->cloudLow};
                amount = levels[layer];
            }
            const int x = PLOT_X + i * STEP;
            if (amount == weatherManager::CLOUD_UNKNOWN)
            {
                screen->fillRect(x, y, STEP, 14, BACKGROUND);
                screen->drawLine(x + 1, y + 5, x + 5, y + 9, SEPARATOR);
                screen->drawLine(x + 5, y + 5, x + 1, y + 9, SEPARATOR);
                continue;
            }
            const uint16_t shade = mixColor(rgb565(17, 22, 31), colors[layer], amount);
            screen->fillRect(x, y, STEP - 1, 14, shade);
            screen->drawFastVLine(x + STEP - 1, y, 14, mixColor(shade, BACKGROUND, 15));
        }
    }
    timeAxis();
}
}
}
