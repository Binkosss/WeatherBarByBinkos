#include "gui_common.h"
#include "weather_icons.h"

namespace gui
{
Arduino_GFX *screen = nullptr;

namespace
{
// Ten sam bufor wystarcza dla każdej cyfry, litery i małej ikony.
uint16_t glyphPixels[16 * 24];

uint16_t readCharacter(const uint8_t *&cursor)
{
    uint16_t code = *cursor++;
    if ((code & 0xE0) == 0xC0 && *cursor != 0)
    {
        code = ((code & 0x1F) << 6) | (*cursor++ & 0x3F);
    }
    return code;
}

const homeGraphics::Glyph &nextGlyph(const uint8_t *&cursor, const homeGraphics::Font &font)
{
    uint16_t code = readCharacter(cursor);
    // Po literze „z” generator umieszcza symbol stopnia i używane polskie znaki.
    switch (code)
    {
    case 0xB0: code = 123; break;
    case 0x142: code = 124; break;
    case 0x15A: code = 125; break;
    case 0x17A: code = 126; break;
    case 0x15B: code = 127; break;
    case 0x107: code = 128; break;
    case 0xF3: code = 129; break;
    }
    if (code < font.first || code > font.last)
    {
        return homeGraphics::SMALL.glyphs['?' - homeGraphics::SMALL.first];
    }
    return font.glyphs[code - font.first];
}

uint16_t blendChannel(int background, int foreground, int coverage)
{
    return (background * (15 - coverage) + foreground * coverage + 7) / 15;
}
}

void drawIconById(Arduino_GFX &display, int16_t x, int16_t y,
                  weatherIcons::IconId iconId, uint8_t size)
{
    const weatherIcons::IconSet &icon = weatherIcons::ICONS[iconId];
    if (size == 24)
    {
        display.draw16bitRGBBitmap(x, y, icon.small, 24, 24);
    }
    else
    {
        display.draw16bitRGBBitmap(x, y, icon.large, 48, 48);
    }
}

void drawGlyph(int16_t x, int16_t baseline, const homeGraphics::Glyph &glyph, uint16_t color)
{
    if (glyph.height == 0)
    {
        return;
    }
    constexpr uint16_t background = uiPalette::BACKGROUND;
    const uint8_t *mask = homeGraphics::COVERAGE + glyph.offset;
    const int count = glyph.width * glyph.height;
    for (int index = 0; index < count; index++)
    {
        // Pierwszy piksel pary zajmuje starsze cztery bity.
        const uint8_t packed = mask[index / 2];
        uint8_t coverage = packed >> 4;
        if (index % 2 != 0)
        {
            coverage = packed & 15;
        }
        const uint16_t red = blendChannel(background >> 11, color >> 11, coverage);
        const uint16_t green = blendChannel((background >> 5) & 63, (color >> 5) & 63, coverage);
        const uint16_t blue = blendChannel(background & 31, color & 31, coverage);
        glyphPixels[index] = (red << 11) | (green << 5) | blue;
    }
    screen->draw16bitRGBBitmap(x, baseline + glyph.top, glyphPixels, glyph.width, glyph.height);
}

int16_t labelWidth(const char *text, const homeGraphics::Font &font)
{
    int16_t width = 0;
    const uint8_t *cursor = reinterpret_cast<const uint8_t *>(text);
    while (*cursor)
    {
        width += nextGlyph(cursor, font).width;
    }
    return width;
}

int16_t drawLabel(int16_t x, int16_t baseline, const char *text, uint16_t color,
                  const homeGraphics::Font &font)
{
    const uint8_t *cursor = reinterpret_cast<const uint8_t *>(text);
    while (*cursor)
    {
        const homeGraphics::Glyph &glyph = nextGlyph(cursor, font);
        drawGlyph(x, baseline, glyph, color);
        x += glyph.width;
    }
    return x;
}

void drawText(Arduino_GFX &display, int16_t x, int16_t y, const char *text,
              uint8_t size, uint16_t color, uint8_t advance)
{
    display.setTextSize(size);
    display.setTextColor(color);
    int16_t letterX = x;
    const uint8_t *cursor = reinterpret_cast<const uint8_t *>(text);
    while (*cursor)
    {
        const uint16_t code = readCharacter(cursor);
        char glyph = '?';
        char accent = 0;
        if (code < 128)
        {
            glyph = static_cast<char>(code);
        }
        else
        {
            // Wbudowany font nie zawiera polskich liter, więc dorysowujemy znaki diakrytyczne.
            switch (code)
            {
            case 0x104: glyph = 'A'; accent = 'o'; break;
            case 0x105: glyph = 'a'; accent = 'o'; break;
            case 0x106: glyph = 'C'; accent = 'a'; break;
            case 0x107: glyph = 'c'; accent = 'a'; break;
            case 0x118: glyph = 'E'; accent = 'o'; break;
            case 0x119: glyph = 'e'; accent = 'o'; break;
            case 0x141: glyph = 'L'; accent = 'l'; break;
            case 0x142: glyph = 'l'; accent = 'l'; break;
            case 0x143: glyph = 'N'; accent = 'a'; break;
            case 0x144: glyph = 'n'; accent = 'a'; break;
            case 0xD3: glyph = 'O'; accent = 'a'; break;
            case 0xF3: glyph = 'o'; accent = 'a'; break;
            case 0x15A: glyph = 'S'; accent = 'a'; break;
            case 0x15B: glyph = 's'; accent = 'a'; break;
            case 0x179: glyph = 'Z'; accent = 'a'; break;
            case 0x17A: glyph = 'z'; accent = 'a'; break;
            case 0x17B: glyph = 'Z'; accent = 'd'; break;
            case 0x17C: glyph = 'z'; accent = 'd'; break;
            default: break;
            }
        }

        display.setCursor(letterX, y);
        display.write(glyph);
        if (accent == 'a')
        {
            display.drawLine(letterX + 3 * size, y - size,
                             letterX + 4 * size, y - 2 * size, color);
        }
        else if (accent == 'o')
        {
            display.drawLine(letterX + 3 * size, y + 7 * size,
                             letterX + 4 * size, y + 8 * size, color);
        }
        else if (accent == 'l')
        {
            display.drawLine(letterX + size, y + 4 * size,
                             letterX + 4 * size, y + 2 * size, color);
        }
        else if (accent == 'd')
        {
            display.fillRect(letterX + 3 * size, y - 2 * size, size, size, color);
        }
        letterX += advance * size;
    }
}

void drawSeparator(Arduino_GFX &display, int16_t x, int16_t y, int16_t height)
{
    display.drawFastVLine(x, y, height, uiPalette::SEPARATOR);
}

void drawWeatherIcon(Arduino_GFX &display, int16_t x, int16_t y,
                     uint8_t weatherCode, bool isDay, uint8_t size)
{
    weatherIcons::IconId iconId = weatherIcons::NOT_AVAILABLE;
    if (weatherCode == 0)
    {
        if (isDay)
        {
            iconId = weatherIcons::CLEAR_DAY;
        }
        else
        {
            iconId = weatherIcons::CLEAR_NIGHT;
        }
    }
    else if (weatherCode == 1)
    {
        if (isDay)
        {
            iconId = weatherIcons::MOSTLY_CLEAR_DAY;
        }
        else
        {
            iconId = weatherIcons::MOSTLY_CLEAR_NIGHT;
        }
    }
    else if (weatherCode == 2)
    {
        if (isDay)
        {
            iconId = weatherIcons::PARTLY_CLOUDY_DAY;
        }
        else
        {
            iconId = weatherIcons::PARTLY_CLOUDY_NIGHT;
        }
    }
    else if (weatherCode == 3)
    {
        iconId = weatherIcons::OVERCAST;
    }
    else if (weatherCode == 45)
    {
        iconId = weatherIcons::FOG;
    }
    else if (weatherCode == 48)
    {
        iconId = weatherIcons::EXTREME_FOG;
    }
    else
    {
        switch (weatherCode)
        {
        case 51:
            iconId = weatherIcons::DRIZZLE;
            break;
        case 53:
            iconId = weatherIcons::OVERCAST_DRIZZLE;
            break;
        case 55:
            iconId = weatherIcons::EXTREME_DRIZZLE;
            break;
        case 56:
            iconId = weatherIcons::SLEET;
            break;
        case 57:
        case 66:
            iconId = weatherIcons::OVERCAST_SLEET;
            break;
        case 67:
            iconId = weatherIcons::EXTREME_SLEET;
            break;
        case 61:
            iconId = weatherIcons::RAIN;
            break;
        case 63:
            iconId = weatherIcons::OVERCAST_RAIN;
            break;
        case 65:
            iconId = weatherIcons::EXTREME_RAIN;
            break;
        case 71:
            iconId = weatherIcons::SNOW;
            break;
        case 73:
            iconId = weatherIcons::OVERCAST_SNOW;
            break;
        case 75:
            iconId = weatherIcons::EXTREME_SNOW;
            break;
        case 77:
            iconId = weatherIcons::SNOWFLAKE;
            break;
        case 80:
        case 81:
            if (isDay)
            {
                iconId = weatherIcons::PARTLY_CLOUDY_DAY_RAIN;
            }
            else
            {
                iconId = weatherIcons::PARTLY_CLOUDY_NIGHT_RAIN;
            }
            break;
        case 82:
            if (isDay)
            {
                iconId = weatherIcons::EXTREME_DAY_RAIN;
            }
            else
            {
                iconId = weatherIcons::EXTREME_NIGHT_RAIN;
            }
            break;
        case 85:
            if (isDay)
            {
                iconId = weatherIcons::PARTLY_CLOUDY_DAY_SNOW;
            }
            else
            {
                iconId = weatherIcons::PARTLY_CLOUDY_NIGHT_SNOW;
            }
            break;
        case 86:
            if (isDay)
            {
                iconId = weatherIcons::EXTREME_DAY_SNOW;
            }
            else
            {
                iconId = weatherIcons::EXTREME_NIGHT_SNOW;
            }
            break;
        case 95:
            iconId = weatherIcons::THUNDERSTORMS;
            break;
        case 97:
            iconId = weatherIcons::EXTREME_THUNDERSTORMS;
            break;
        case 96:
            iconId = weatherIcons::THUNDERSTORMS_HAIL;
            break;
        case 99:
            iconId = weatherIcons::EXTREME_THUNDERSTORMS_HAIL;
            break;
        default:
            break;
        }
    }
    drawIconById(display, x, y, iconId, size);
}
}
