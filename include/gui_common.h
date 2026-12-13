#pragma once

#include <Arduino_GFX_Library.h>
#include "home_graphics.h"
#include "Configs/debug_config.h"
#if DEBUG_ICONS
#include "weather_icons.h"
#endif

namespace uiPalette
{
constexpr uint16_t rgb565(uint8_t red, uint8_t green, uint8_t blue)
{
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
}

constexpr uint16_t BACKGROUND = rgb565(0x08, 0x0B, 0x10);
constexpr uint16_t PRIMARY = rgb565(0xE2, 0xE8, 0xF0);
constexpr uint16_t SECONDARY = rgb565(0x94, 0xA3, 0xB8);
constexpr uint16_t COLD = rgb565(0xA5, 0xD8, 0xF3);
constexpr uint16_t WARM = rgb565(0xF4, 0xC7, 0xA1);
constexpr uint16_t SUN = rgb565(0xF5, 0xD9, 0x8B);
constexpr uint16_t CLOUD = rgb565(0xC7, 0xD2, 0xE6);
constexpr uint16_t HIGH_CLOUD = rgb565(0xC4, 0xB5, 0xFD);
constexpr uint16_t MID_CLOUD = rgb565(0x94, 0xB9, 0xE0);
constexpr uint16_t LOW_CLOUD = rgb565(0xA5, 0xD8, 0xF3);
constexpr uint16_t WIND = rgb565(0xA7, 0xDF, 0xC4);
constexpr uint16_t SEPARATOR = rgb565(0x25, 0x2D, 0x38);
}

namespace gui
{
extern Arduino_GFX *screen;
#if DEBUG_ICONS
void drawIconById(Arduino_GFX &display, int16_t x, int16_t y,
                  weatherIcons::IconId iconId, uint8_t size);
#endif

void drawGlyph(int16_t x, int16_t baseline, const homeGraphics::Glyph &glyph, uint16_t color);
int16_t labelWidth(const char *text, const homeGraphics::Font &font = homeGraphics::SMALL);
int16_t drawLabel(int16_t x, int16_t baseline, const char *text, uint16_t color,
                  const homeGraphics::Font &font = homeGraphics::SMALL);
void drawText(Arduino_GFX &display, int16_t x, int16_t y, const char *text,
              uint8_t size, uint16_t color, uint8_t advance = 6);
void drawSeparator(Arduino_GFX &display, int16_t x, int16_t y, int16_t height);
void drawWeatherIcon(Arduino_GFX &display, int16_t x, int16_t y,
                     uint8_t weatherCode, bool isDay, uint8_t size = 48);
}
