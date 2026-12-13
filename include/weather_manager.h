#pragma once

#include <stddef.h>
#include <stdint.h>
#include <time.h>

namespace weatherManager
{
constexpr uint8_t HOURLY_COUNT = 24;
constexpr uint8_t DAILY_COUNT = 5;

struct HourlyForecast
{
    time_t time;
    float temperature;
    uint8_t weatherCode;
    uint8_t precipitationProbability;
};

struct DailyForecast
{
    time_t date;
    float minimumTemperature;
    float maximumTemperature;
    uint8_t weatherCode;
    time_t sunrise;
    time_t sunset;
};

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
// Po aktualizacji prognozy zawartość wskazanego rekordu może się zmienić.
const HourlyForecast *getHourly(size_t index);
const DailyForecast *getDaily(size_t index);
bool isStale();
uint32_t revision();
}
