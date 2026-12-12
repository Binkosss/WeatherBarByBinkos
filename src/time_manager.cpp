#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#include "time_manager.h"
#include "weather_config.h"

namespace timeManager
{
namespace
{
constexpr time_t MINIMUM_VALID_TIME = 1704067200;
uint32_t lastSyncRequestAt = 0;
uint32_t lastClockLogAt = 0;
bool syncRequested = false;
bool synchronized = false;
bool wasConnected = false;
}

void begin()
{
    // Reguła POSIX obejmuje zmianę czasu w ostatnie niedziele marca i października.
    setenv("TZ", "CET-1CEST,M3.5.0/2,M10.5.0/3", 1);
    tzset();
    Serial.println("Time waiting for NTP");
}

void update(bool wifiConnected)
{
    const uint32_t now = millis();

    if (!wifiConnected)
    {
        wasConnected = false;
        return;
    }

    uint32_t interval = weatherConfig::NTP_RETRY_INTERVAL_MS;
    if (synchronized)
    {
        interval = weatherConfig::NTP_SYNC_INTERVAL_MS;
    }

    if (!wasConnected || now - lastSyncRequestAt >= interval)
    {
        NTP.begin("pool.ntp.org", "time.nist.gov");
        lastSyncRequestAt = now;
        syncRequested = true;
        Serial.println("NTP synchronization requested");
    }
    wasConnected = true;

    if (!synchronized && time(nullptr) >= MINIMUM_VALID_TIME)
    {
        synchronized = true;
        Serial.println("NTP time available");
    }

    if (!synchronized && syncRequested &&
        now - lastSyncRequestAt >= weatherConfig::NTP_STATUS_TIMEOUT_MS)
    {
        Serial.println("NTP not synchronized yet");
        syncRequested = false;
    }

    if (synchronized && now - lastClockLogAt >= weatherConfig::CLOCK_LOG_INTERVAL_MS)
    {
        time_t currentTime = time(nullptr);
        tm localTime;
        localtime_r(&currentTime, &localTime);
        char formattedTime[24];
        strftime(formattedTime, sizeof(formattedTime), "%Y-%m-%d %H:%M:%S", &localTime);
        Serial.print("Warsaw time: ");
        Serial.println(formattedTime);
        lastClockLogAt = now;
    }
}

bool isSynchronized()
{
    return synchronized;
}
}
