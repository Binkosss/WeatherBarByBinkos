#pragma once

namespace buttonManager
{
enum class Gesture
{
    None,
    SingleTap,
    DoubleTap,
    BrightnessHold,
    PinHold
};

void begin();
Gesture update();
void setBrightnessMode(bool enabled);
bool isPressed();
}
