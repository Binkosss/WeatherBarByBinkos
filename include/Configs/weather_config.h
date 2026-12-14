#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef ARDUINO
#include "secrets.h"
#endif

namespace weatherConfig
{
// Podglądy publikowane w repozytorium zawsze używają przykładowej lokalizacji.
#ifdef WEATHER_LOCATION_NAME
constexpr char LOCATION_NAME[] = WEATHER_LOCATION_NAME;
constexpr float LATITUDE = WEATHER_LATITUDE;
constexpr float LONGITUDE = WEATHER_LONGITUDE;
#else
constexpr char LOCATION_NAME[] = "Gdynia";
constexpr float LATITUDE = 54.52f;
constexpr float LONGITUDE = 18.53f;
#endif

constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t NTP_RETRY_INTERVAL_MS = 30000;
constexpr uint32_t NTP_SYNC_INTERVAL_MS = 3600000;
constexpr uint32_t NTP_STATUS_TIMEOUT_MS = 10000;
constexpr uint32_t CLOCK_LOG_INTERVAL_MS = 60000;
constexpr uint32_t WEATHER_UPDATE_INTERVAL_MS = 900000;
constexpr uint32_t WEATHER_RETRY_INTERVAL_MS = 30000;
constexpr uint32_t NETWORK_TIMEOUT_MS = 5000;
constexpr uint32_t WEATHER_BODY_TOTAL_TIMEOUT_MS = 20000;
constexpr uint32_t WEATHER_STALE_AFTER_MS = 3600000;
constexpr size_t MAX_JSON_BYTES = 8192;
constexpr size_t JSON_FILTER_CAPACITY = 1024;
constexpr size_t JSON_DOCUMENT_CAPACITY = 6144;
}
