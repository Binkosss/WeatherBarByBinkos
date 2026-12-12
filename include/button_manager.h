#pragma once

namespace buttonManager
{
enum class Gesture
{
    None,
    SingleTap,
    DoubleTap,
    BrightnessHold
};

void begin();
Gesture update();
}
