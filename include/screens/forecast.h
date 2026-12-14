#pragma once

#include "gui_common.h"
#include "weather_manager.h"

namespace gui
{
namespace forecast
{
constexpr int HOURS = 24;
constexpr int PLOT_X = 110;
constexpr int STEP = 7;

void setHour(time_t hour);
const weatherManager::HourlyForecast *at(int index);
const weatherManager::DailyForecast *day(int index);
void center(int x, int baseline, const char *text, uint16_t color,
            const homeGraphics::Font &font = homeGraphics::SMALL);
void timeAxis();
uint16_t mixColor(uint16_t from, uint16_t to, int percent);

enum class Chart
{
    Temperature,
    Rain,
    Wind
};
void drawChart(Chart chart, const float *values, float minimum, float maximum);

void hourly(bool full);
void temperature(bool full);
void precipitation(bool full);
void clouds(bool full);
void daily(bool full);
void wind(bool full);
void details(bool full);
}
}
