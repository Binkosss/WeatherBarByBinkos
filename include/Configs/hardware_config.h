#pragma once

#include <stdint.h>

namespace hardware {
constexpr int8_t Sck = 18;
constexpr int8_t Mosi = 19;
// The SPI driver configures this input; the display has no MISO wire.
constexpr int8_t UnusedMiso = 16;
constexpr int8_t Cs = 17;
constexpr int8_t Reset = 20;
constexpr int8_t Dc = 21;
constexpr int8_t Backlight = 22;
constexpr int8_t TouchButton = 4;
constexpr bool TouchActiveHigh = true;

constexpr int16_t NativeWidth = 76;
constexpr int16_t NativeHeight = 284;
constexpr uint8_t ColumnOffset = 82;
constexpr uint8_t RowOffset = 18;
constexpr uint8_t Rotation = 3;
constexpr int32_t SpiFrequency = 10000000;

// Set false if the module's backlight turns on with a HIGH level.
constexpr bool BacklightActiveLow = true;
constexpr uint32_t BacklightPwmFrequency = 20000;
}  // namespace hardware
