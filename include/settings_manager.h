#pragma once

#include <stdint.h>

namespace settingsManager
{
uint8_t begin();
bool saveBrightness(uint8_t brightness);
uint8_t defaultView();
bool saveDefaultView(uint8_t viewId);
}
