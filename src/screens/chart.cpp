#include "screens/forecast.h"

namespace gui
{
namespace forecast
{
using namespace uiPalette;
using namespace homeGraphics;

namespace
{
constexpr int TOP = 8;
constexpr int BOTTOM = 56;
constexpr int HEIGHT = BOTTOM - TOP;
constexpr int GRID = HEIGHT / 4;

// Nachylenie zanika na ekstremach. Krzywa nie wychodzi poza sąsiednie pomiary.
float tangent(const float *values, int i)
{
    if (i == 0 || i == HOURS - 1 || !isfinite(values[i - 1]) || !isfinite(values[i + 1]))
    {
        return 0;
    }
    const float left = values[i] - values[i - 1];
    const float right = values[i + 1] - values[i];
    if (left * right <= 0)
    {
        return 0;
    }
    return 2 * left * right / (left + right);
}

float sampleCurve(const float *values, int x)
{
    const int distance = x - STEP / 2;
    if (distance <= 0)
    {
        return values[0];
    }
    const int i = distance / STEP;
    if (i >= HOURS - 1 || distance % STEP == 0)
    {
        return values[i];
    }
    if (!isfinite(values[i]) || !isfinite(values[i + 1]))
    {
        return NAN;
    }
    const float t = float(distance % STEP) / STEP;
    const float u = 1 - t;
    return values[i] + t * t * (3 - 2 * t) * (values[i + 1] - values[i]) +
           u * t * (u * tangent(values, i) - t * tangent(values, i + 1));
}
}

void drawChart(Chart chart, const float *values, float minimum, float maximum)
{
    const bool bars = chart == Chart::Rain;
    const bool temperaturePlot = chart == Chart::Temperature;
    const float step = (maximum - minimum) / 4;
    bool hasData = false;
    for (int i = 0; i < HOURS; i++)
    {
        if (isfinite(values[i]))
        {
            hasData = true;
            break;
        }
    }
    screen->fillRect(80, 2, 28, 60, BACKGROUND);
    for (int i = 0; i <= 4; i++)
    {
        char label[12];
        const float tick = maximum - step * i;
        if (!hasData)
        {
            strcpy(label, "--");
        }
        else if (temperaturePlot)
        {
            snprintf(label, sizeof(label), "%.0f°", tick);
        }
        else if (bars)
        {
            snprintf(label, sizeof(label), "%.0f%%", tick);
        }
        else
        {
            snprintf(label, sizeof(label), "%.0f", tick);
        }
        drawLabel(105 - labelWidth(label, CAPTION), TOP + i * GRID + 4, label, SECONDARY, CAPTION);
    }

    // Jeden pionowy pasek RGB565 zamiast bufora całego wykresu.
    uint16_t strip[HEIGHT + 5];
    const int width = STEP * HOURS;
    float previous = NAN;
    for (int x = 0; x < width; x++)
    {
        float value;
        uint16_t color = uiPalette::WIND;
        if (bars)
        {
            value = values[x / STEP];
            color = COLD;
        }
        else
        {
            value = sampleCurve(values, x);
            if (temperaturePlot)
            {
                color = mixColor(COLD, HIGH_CLOUD, x * 100 / (width - 1));
            }
        }
        const float line = (maximum - value) * HEIGHT / (maximum - minimum);
        // Przy stromym odcinku zwiększamy pokrycie w pionie, by linia nie miała przerw.
        float radius = 1.0f;
        if (!bars && isfinite(previous) && isfinite(line))
        {
            const float slope = line - previous;
            radius = fmaxf(1, sqrtf(1 + slope * slope * 0.6f));
        }
        previous = line;
        for (int y = -2; y <= HEIGHT + 2; y++)
        {
            uint16_t pixel = BACKGROUND;
            if (y % GRID == 0)
            {
                pixel = SEPARATOR;
                if (temperaturePlot && maximum - y / GRID * step == 0)
                {
                    pixel = mixColor(SEPARATOR, SECONDARY, 22);
                }
            }
            if (isfinite(value))
            {
                const float distance = y - line;
                if (bars)
                {
                    if (value > 0 && x % STEP > 0 && x % STEP < STEP - 1 &&
                        y < HEIGHT && distance > -1)
                    {
                        int alpha = 90;
                        if (distance < 0)
                        {
                            alpha = int((1 + distance) * 90);
                        }
                        pixel = mixColor(pixel, color, alpha);
                    }
                }
                else
                {
                    if (distance > 0 && y <= HEIGHT)
                    {
                        pixel = mixColor(pixel, color, 10 + (HEIGHT - y) * 28 / HEIGHT);
                    }
                    const float edge = fabsf(distance);
                    if (edge < radius + 0.5f)
                    {
                        int alpha = 100;
                        if (edge > radius - 0.5f)
                        {
                            alpha = int((radius + 0.5f - edge) * 100);
                        }
                        pixel = mixColor(pixel, color, alpha);
                    }
                }
            }
            strip[y + 2] = pixel;
        }
        screen->draw16bitRGBBitmap(PLOT_X + x, TOP - 2, strip, 1, HEIGHT + 5);
    }
    timeAxis();
}
}
}
