#pragma once

namespace buttonManager
{
enum class Gesture
{
    None,
    SingleTap,
    DoubleTap,
    PinHold,
    BrightnessHold
};

void begin();
Gesture update();
}
