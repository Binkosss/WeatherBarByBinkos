#pragma once

namespace gui
{
namespace home
{
void invalidate();
void draw(bool wifiConnected, bool timeSynchronized);
void update(bool wifiConnected, bool timeSynchronized);
}
}
