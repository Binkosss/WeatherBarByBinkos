#pragma once

#include <stdint.h>
#include <time.h>

namespace weatherManager
{
struct CurrentWeather
{
    float temperature;
    float apparentTemperature;
    uint8_t humidity;
    uint8_t weatherCode;
    float windSpeed;
    time_t sunrise;
    time_t sunset;
};

void update(bool wifiConnected, bool timeSynchronized);
bool getCurrent(CurrentWeather &weather);
bool isStale();
uint32_t revision();
}
