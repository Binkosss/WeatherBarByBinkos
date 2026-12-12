#pragma once

namespace buttonManager
{
enum class Gesture
{
    None,
    SingleTap,
    BrightnessHold,
    SetDefaultHold
};

void begin();
Gesture update();
void setBrightnessMode(bool enabled);
bool isPressed();
}
