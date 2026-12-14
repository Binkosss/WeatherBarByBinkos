#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <math.h>
#include <time.h>

#include "Configs/weather_ca.h"
#include "Configs/weather_config.h"
#include "weather_manager.h"
#include "Configs/debug_config.h"

namespace weatherManager
{
namespace
{
constexpr int32_t MINIMUM_API_TIME = 1704067200;

struct WeatherData
{
    time_t currentTime;
    float temperature;
    float apparentTemperature;
    uint8_t humidity;
    uint8_t weatherCode;
    float windSpeed;
    uint16_t windDirection;
    float pressureMsl;
    uint8_t precipitationProbability;
    HourlyForecast hourly[HOURLY_COUNT];
    DailyForecast daily[DAILY_COUNT];
};

WeatherData lastWeather;
bool hasWeather = false;
bool wasConnected = false;
uint32_t lastAttemptAt = 0;
bool hasAttempted = false;
uint32_t lastSuccessAt = 0;
bool lastAttemptFailed = false;
uint32_t dataRevision = 0;
uint32_t attemptCount = 0;
uint32_t consecutiveFailures = 0;
bool lastReportedStale = false;

struct LimitedResponse
{
    char bytes[weatherConfig::MAX_JSON_BYTES];
    size_t bytesReceived = 0;
    bool tooLarge = false;
};

LimitedResponse response;

bool staleAt(uint32_t now)
{
    return hasWeather && now - lastSuccessAt >= weatherConfig::WEATHER_STALE_AFTER_MS;
}

void reportStaleTransition(uint32_t now)
{
    const bool stale = staleAt(now);
    if (stale == lastReportedStale)
    {
        return;
    }
    lastReportedStale = stale;
#if DEBUG_WEATHER
    Serial.print("Weather freshness: ");
    Serial.print(stale ? "stale" : "current");
    Serial.print(", age: ");
    Serial.print((now - lastSuccessAt) / 1000);
    Serial.println(" s (age threshold)");
#endif
}

bool readNumber(JsonVariantConst value, float &number)
{
    if (!value.is<float>() && !value.is<int>())
    {
        return false;
    }

    number = value.as<float>();
    return isfinite(number);
}

bool readInteger(JsonVariantConst value, int32_t minimum, int32_t maximum, int32_t &number)
{
    if (!value.is<int32_t>())
    {
        return false;
    }

    number = value.as<int32_t>();
    return number >= minimum && number <= maximum;
}

uint8_t readCloudCover(JsonArrayConst series, uint8_t index)
{
    int32_t percent;
    if (series.size() != HOURLY_COUNT || !readInteger(series[index], 0, 100, percent))
    {
        return CLOUD_UNKNOWN;
    }
    return percent;
}

bool readForecast(JsonDocument &document, WeatherData &candidate)
{
    JsonObjectConst current = document["current"];
    JsonObjectConst hourly = document["hourly"];
    JsonObjectConst daily = document["daily"];
    int32_t number;

    if (!readInteger(current["time"], MINIMUM_API_TIME, INT32_MAX, number))
    {
        return false;
    }
    candidate.currentTime = number;

    if (!readNumber(current["temperature_2m"], candidate.temperature) ||
        !readNumber(current["apparent_temperature"], candidate.apparentTemperature) ||
        !readNumber(current["wind_speed_10m"], candidate.windSpeed))
    {
        return false;
    }

    if (!readInteger(current["relative_humidity_2m"], 0, 100, number))
    {
        return false;
    }
    candidate.humidity = number;

    if (!readInteger(current["weather_code"], 0, 99, number))
    {
        return false;
    }
    candidate.weatherCode = number;

    if (!readInteger(current["wind_direction_10m"], 0, 360, number) ||
        candidate.windSpeed < 0 || candidate.windSpeed > 1000)
    {
        return false;
    }
    candidate.windDirection = number;
    if (!readNumber(current["pressure_msl"], candidate.pressureMsl) ||
        candidate.pressureMsl < 100 || candidate.pressureMsl > 1200)
    {
        candidate.pressureMsl = 0;
    }

    JsonArrayConst hourlyTime = hourly["time"].as<JsonArrayConst>();
    JsonArrayConst hourlyTemperature = hourly["temperature_2m"].as<JsonArrayConst>();
    JsonArrayConst hourlyCode = hourly["weather_code"].as<JsonArrayConst>();
    JsonArrayConst hourlyProbability = hourly["precipitation_probability"].as<JsonArrayConst>();

    JsonArrayConst daylight = hourly["is_day"].as<JsonArrayConst>();
    JsonArrayConst wind = hourly["wind_speed_10m"].as<JsonArrayConst>();
    JsonArrayConst high = hourly["cloud_cover_high"].as<JsonArrayConst>();
    JsonArrayConst mid = hourly["cloud_cover_mid"].as<JsonArrayConst>();
    JsonArrayConst low = hourly["cloud_cover_low"].as<JsonArrayConst>();

    if (daylight.size() != HOURLY_COUNT || hourlyTime.size() != HOURLY_COUNT ||
        hourlyTemperature.size() != HOURLY_COUNT ||
        hourlyCode.size() != HOURLY_COUNT ||
        hourlyProbability.size() != HOURLY_COUNT)
    {
        return false;
    }

    for (uint8_t index = 0; index < HOURLY_COUNT; index++)
    {
        if (!readInteger(hourlyTime[index], MINIMUM_API_TIME, INT32_MAX, number))
        {
            return false;
        }
        HourlyForecast &hour = candidate.hourly[index];
        hour.time = number;
        if (index > 0 && hour.time - candidate.hourly[index - 1].time != 3600)
        {
            return false;
        }
        if (!readInteger(daylight[index], 0, 1, number))
        {
            return false;
        }
        hour.isDay = number == 1;
        if (wind.size() != HOURLY_COUNT || !readNumber(wind[index], hour.windSpeed) ||
            hour.windSpeed < 0 || hour.windSpeed > 1000)
        {
            hour.windSpeed = -1;
        }
        hour.cloudHigh = readCloudCover(high, index);
        hour.cloudMid = readCloudCover(mid, index);
        hour.cloudLow = readCloudCover(low, index);

        if (!readNumber(hourlyTemperature[index], hour.temperature) || fabsf(hour.temperature) > 150)
        {
            return false;
        }

        if (!readInteger(hourlyCode[index], 0, 99, number))
        {
            return false;
        }
        hour.weatherCode = number;

        if (!readInteger(hourlyProbability[index], 0, 100, number))
        {
            return false;
        }
        hour.precipitationProbability = number;
    }
    candidate.precipitationProbability = candidate.hourly[0].precipitationProbability;

    JsonArrayConst dailyTime = daily["time"].as<JsonArrayConst>();
    JsonArrayConst dailyMinimum = daily["temperature_2m_min"].as<JsonArrayConst>();
    JsonArrayConst dailyMaximum = daily["temperature_2m_max"].as<JsonArrayConst>();
    JsonArrayConst dailyCode = daily["weather_code"].as<JsonArrayConst>();
    JsonArrayConst dailySunrise = daily["sunrise"].as<JsonArrayConst>();
    JsonArrayConst dailySunset = daily["sunset"].as<JsonArrayConst>();

    if (dailyTime.size() != DAILY_COUNT || dailyMinimum.size() != DAILY_COUNT ||
        dailyMaximum.size() != DAILY_COUNT || dailyCode.size() != DAILY_COUNT ||
        dailySunrise.size() != DAILY_COUNT || dailySunset.size() != DAILY_COUNT)
    {
        return false;
    }

    for (uint8_t index = 0; index < DAILY_COUNT; index++)
    {
        if (!readInteger(dailyTime[index], MINIMUM_API_TIME, INT32_MAX, number))
        {
            return false;
        }
        candidate.daily[index].date = number;

        if (!readNumber(dailyMinimum[index], candidate.daily[index].minimumTemperature) ||
            !readNumber(dailyMaximum[index], candidate.daily[index].maximumTemperature) ||
            fabsf(candidate.daily[index].minimumTemperature) > 150 ||
            fabsf(candidate.daily[index].maximumTemperature) > 150)
        {
            return false;
        }

        if (!readInteger(dailyCode[index], 0, 99, number))
        {
            return false;
        }
        candidate.daily[index].weatherCode = number;

        if (!readInteger(dailySunrise[index], MINIMUM_API_TIME, INT32_MAX, number))
        {
            return false;
        }
        candidate.daily[index].sunrise = number;

        if (!readInteger(dailySunset[index], MINIMUM_API_TIME, INT32_MAX, number))
        {
            return false;
        }
        candidate.daily[index].sunset = number;
    }

    return true;
}

#if DEBUG_WEATHER_DATA
void printTime(time_t value, const char *format)
{
    tm localTime;
    localtime_r(&value, &localTime);
    char text[24];
    strftime(text, sizeof(text), format, &localTime);
    Serial.print(text);
}

void printWeather(const WeatherData &weather)
{
    Serial.print("Weather ");
    Serial.print(weatherConfig::LOCATION_NAME);
    Serial.print(" at ");
    printTime(weather.currentTime, "%Y-%m-%d %H:%M");
    Serial.println();
    Serial.print("Temperature / feels like: ");
    Serial.print(weather.temperature, 1);
    Serial.print(" / ");
    Serial.print(weather.apparentTemperature, 1);
    Serial.println(" C");
    Serial.print("Humidity: ");
    Serial.print(weather.humidity);
    Serial.print("%, WMO: ");
    Serial.println(weather.weatherCode);
    Serial.print("Wind: ");
    Serial.print(weather.windSpeed, 1);
    Serial.print(" km/h, direction: ");
    Serial.print(weather.windDirection);
    Serial.print(" deg, rain probability: ");
    Serial.print(weather.precipitationProbability);
    Serial.println('%');

    for (uint8_t index = 0; index < HOURLY_COUNT; index++)
    {
        Serial.print("Hour ");
        printTime(weather.hourly[index].time, "%m-%d %H:%M");
        Serial.print(" T=");
        Serial.print(weather.hourly[index].temperature, 1);
        Serial.print(" C WMO=");
        Serial.print(weather.hourly[index].weatherCode);
        Serial.print(" rain=");
        Serial.print(weather.hourly[index].precipitationProbability);
        Serial.println('%');
    }

    for (uint8_t index = 0; index < DAILY_COUNT; index++)
    {
        Serial.print("Day ");
        printTime(weather.daily[index].date, "%Y-%m-%d");
        Serial.print(" min/max=");
        Serial.print(weather.daily[index].minimumTemperature, 1);
        Serial.print('/');
        Serial.print(weather.daily[index].maximumTemperature, 1);
        Serial.print(" C WMO=");
        Serial.print(weather.daily[index].weatherCode);
        Serial.print(" sunrise=");
        printTime(weather.daily[index].sunrise, "%H:%M");
        Serial.print(" sunset=");
        printTime(weather.daily[index].sunset, "%H:%M");
        Serial.println();
    }
}
#endif

bool fetchWeather(WeatherData &candidate)
{
    String url = "https://api.open-meteo.com/v1/forecast?latitude=";
    url += String(weatherConfig::LATITUDE, 5);
    url += "&longitude=";
    url += String(weatherConfig::LONGITUDE, 5);
    url += "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m,wind_direction_10m,pressure_msl";
    url += "&hourly=temperature_2m,weather_code,precipitation_probability,is_day,wind_speed_10m";
    url += ",cloud_cover_high,cloud_cover_mid,cloud_cover_low&forecast_hours=";
    url += String(HOURLY_COUNT);
    url += "&daily=temperature_2m_min,temperature_2m_max,weather_code,sunrise,sunset&forecast_days=5";
    url += "&timezone=Europe%2FWarsaw&timeformat=unixtime";

    BearSSL::X509List certificate(WEATHER_CA);
    BearSSL::WiFiClientSecure client;
    client.setTrustAnchors(&certificate);
    client.setTimeout(weatherConfig::NETWORK_TIMEOUT_MS);

    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(weatherConfig::NETWORK_TIMEOUT_MS);

    if (!http.begin(client, url))
    {
#if DEBUG_ERRORS
        Serial.println("Weather HTTPS setup failed");
#endif
        return false;
    }

#if DEBUG_PERFORMANCE
    Serial.print("[PERF] Free heap before HTTPS: ");
    Serial.println(rp2040.getFreeHeap());
    const uint32_t requestStartedAt = millis();
#endif
    const int statusCode = http.GET();
#if DEBUG_PERFORMANCE
    Serial.print("[PERF] HTTP GET including DNS/TCP/TLS: ");
    Serial.print(millis() - requestStartedAt);
    Serial.println(" ms");
#endif
#if DEBUG_WEATHER
    Serial.print("Weather HTTP status: ");
    Serial.println(statusCode);
#endif
    if (statusCode != HTTP_CODE_OK)
    {
#if DEBUG_ERRORS
        if (statusCode < 0)
        {
            Serial.print("Weather connection error: ");
            Serial.println(HTTPClient::errorToString(statusCode));
            char tlsError[128];
            const int tlsCode = client.getLastSSLError(tlsError, sizeof(tlsError));
            Serial.print("Weather TLS error: ");
            Serial.print(tlsCode);
            Serial.print(" ");
            if (tlsCode == 0)
            {
                Serial.println("none; check DNS, TCP or timeout");
            }
            else
            {
                Serial.println(tlsError);
            }
        }
#endif
        http.end();
        return false;
    }

    const int contentLength = http.getSize();
#if DEBUG_WEATHER
    Serial.print("Weather declared bytes: ");
    Serial.println(contentLength);
#endif
    if (contentLength > static_cast<int>(weatherConfig::MAX_JSON_BYTES))
    {
#if DEBUG_ERRORS
        Serial.println("Weather received bytes: 0 (body skipped)");
        Serial.println("Weather response exceeds size limit");
#endif
        http.end();
        return false;
    }

    response.bytesReceived = 0;
    response.tooLarge = false;
    // Strumień HTTPClient dekoduje chunked; czekamy na kolejne fragmenty TLS.
    WiFiClient &body = http.getStream();
    const uint32_t bodyStartedAt = millis();
    uint32_t lastBodyByteAt = bodyStartedAt;
    bool bodyFinished = false;
    const char *bodyEndReason = "timeout";
    while (millis() - bodyStartedAt < weatherConfig::WEATHER_BODY_TOTAL_TIMEOUT_MS &&
           millis() - lastBodyByteAt < weatherConfig::NETWORK_TIMEOUT_MS)
    {
        const int availableBytes = body.available();
        if (availableBytes > 0)
        {
            const size_t remaining = sizeof(response.bytes) - response.bytesReceived;
            if (static_cast<size_t>(availableBytes) > remaining)
            {
                response.tooLarge = true;
                bodyEndReason = "size limit";
                break;
            }
            const int received = body.read(
                reinterpret_cast<uint8_t *>(response.bytes + response.bytesReceived),
                availableBytes);
            if (received > 0)
            {
                response.bytesReceived += received;
                lastBodyByteAt = millis();
            }
        }
        if (contentLength >= 0 && response.bytesReceived == static_cast<size_t>(contentLength))
        {
            bodyFinished = true;
            bodyEndReason = "declared length";
            break;
        }
        if (body.available() == 0 && !body.connected())
        {
            bodyFinished = true;
            bodyEndReason = "connection closed";
            break;
        }
        yield();
    }
#if DEBUG_PERFORMANCE
    Serial.print("[PERF] HTTP body read: ");
    Serial.print(millis() - bodyStartedAt);
    Serial.print(" ms, free heap: ");
    Serial.println(rp2040.getFreeHeap());
#endif
#if DEBUG_WEATHER
    Serial.print("Weather received bytes: ");
    if (response.tooLarge)
    {
        Serial.print("more than ");
    }
    Serial.println(response.bytesReceived);
    Serial.print("Weather body end: ");
    Serial.println(bodyEndReason);
#endif
    if (response.tooLarge)
    {
#if DEBUG_ERRORS
        Serial.println("Weather response exceeds size limit");
#endif
        http.end();
        return false;
    }
    if (response.bytesReceived == 0)
    {
#if DEBUG_ERRORS
        Serial.println("Weather body error: empty response");
#endif
        http.end();
        return false;
    }
    if (contentLength >= 0 && response.bytesReceived != static_cast<size_t>(contentLength))
    {
#if DEBUG_ERRORS
        Serial.println("Weather response length mismatch");
#endif
        http.end();
        return false;
    }
    if (!bodyFinished)
    {
#if DEBUG_ERRORS
        Serial.println("Weather body ended before HTTP completion; checking JSON");
#endif
    }

    StaticJsonDocument<weatherConfig::JSON_FILTER_CAPACITY> filter;
    filter["current"]["time"] = true;
    filter["current"]["temperature_2m"] = true;
    filter["current"]["apparent_temperature"] = true;
    filter["current"]["relative_humidity_2m"] = true;
    filter["current"]["weather_code"] = true;
    filter["current"]["wind_speed_10m"] = true;
    filter["current"]["wind_direction_10m"] = true;
    filter["current"]["pressure_msl"] = true;
    filter["hourly"]["is_day"] = true;
    filter["hourly"]["wind_speed_10m"] = true;
    filter["hourly"]["cloud_cover_high"] = true;
    filter["hourly"]["cloud_cover_mid"] = true;
    filter["hourly"]["cloud_cover_low"] = true;
    filter["hourly"]["time"] = true;
    filter["hourly"]["temperature_2m"] = true;
    filter["hourly"]["weather_code"] = true;
    filter["hourly"]["precipitation_probability"] = true;
    filter["daily"]["time"] = true;
    filter["daily"]["temperature_2m_min"] = true;
    filter["daily"]["temperature_2m_max"] = true;
    filter["daily"]["weather_code"] = true;
    filter["daily"]["sunrise"] = true;
    filter["daily"]["sunset"] = true;

    // Klucze są odczytywane bez kopiowania z modyfikowalnego bufora odpowiedzi.
    constexpr size_t metadata = JSON_OBJECT_SIZE(3) + JSON_OBJECT_SIZE(8) +
        JSON_OBJECT_SIZE(9) + JSON_OBJECT_SIZE(6);
    static_assert(metadata <= weatherConfig::JSON_FILTER_CAPACITY, "JSON filter too small");
    static_assert(metadata + 9 * JSON_ARRAY_SIZE(HOURLY_COUNT) + 6 * JSON_ARRAY_SIZE(DAILY_COUNT)
        <= weatherConfig::JSON_DOCUMENT_CAPACITY, "JSON document too small");
    DynamicJsonDocument document(weatherConfig::JSON_DOCUMENT_CAPACITY);
#if DEBUG_PERFORMANCE
    const uint32_t parseStartedAt = millis();
#endif
    DeserializationError error = deserializeJson(document, response.bytes, response.bytesReceived,
        DeserializationOption::Filter(filter), DeserializationOption::NestingLimit(4));
#if DEBUG_PERFORMANCE
    Serial.print("[PERF] JSON parse: ");
    Serial.print(millis() - parseStartedAt);
    Serial.print(" ms, free heap: ");
    Serial.println(rp2040.getFreeHeap());
#endif
    http.end();

#if DEBUG_WEATHER
    Serial.print("Weather JSON parse: ");
    Serial.println(error.c_str());
#endif
    if (error)
    {
        return false;
    }

    if (!readForecast(document, candidate))
    {
#if DEBUG_ERRORS
        Serial.println("Weather API data invalid");
#endif
        return false;
    }

    return true;
}
}

void update(bool wifiConnected, bool timeSynchronized)
{
    const uint32_t now = millis();
    reportStaleTransition(now);
    if (!wifiConnected)
    {
        if (wasConnected && hasWeather)
        {
#if DEBUG_WEATHER
            Serial.println("Weather offline: keeping last valid data in RAM");
#endif
        }
        wasConnected = false;
        return;
    }

    if (!timeSynchronized)
    {
        return;
    }

    const bool newlyConnected = !wasConnected;
    wasConnected = true;

    if (hasWeather && !lastAttemptFailed && !newlyConnected &&
        now - lastSuccessAt < weatherConfig::WEATHER_UPDATE_INTERVAL_MS)
    {
        return;
    }

    if (hasAttempted && !newlyConnected &&
        now - lastAttemptAt < weatherConfig::WEATHER_RETRY_INTERVAL_MS)
    {
        return;
    }

    lastAttemptAt = now;
    hasAttempted = true;
    attemptCount++;
#if DEBUG_WEATHER
    Serial.print("Weather attempt: ");
    Serial.print(attemptCount);
    Serial.print(", consecutive failures: ");
    Serial.print(consecutiveFailures);
    if (hasWeather)
    {
        Serial.print(", last valid age: ");
        Serial.print((now - lastSuccessAt) / 1000);
        Serial.print(" s");
    }
    Serial.println();
#endif
    WeatherData candidate;
#if DEBUG_PERFORMANCE
    const uint32_t fetchStartedAt = millis();
#endif
    const bool fetchSucceeded = fetchWeather(candidate);
#if DEBUG_PERFORMANCE
    Serial.print("[PERF] Weather fetch: ");
    Serial.print(millis() - fetchStartedAt);
    Serial.println(" ms");
#endif
    if (fetchSucceeded)
    {
        lastWeather = candidate;
        hasWeather = true;
        lastAttemptFailed = false;
        consecutiveFailures = 0;
        lastSuccessAt = millis();
        dataRevision++;
#if DEBUG_WEATHER
        Serial.println("Weather data updated");
#endif
#if DEBUG_WEATHER_DATA
        printWeather(lastWeather);
#endif
    }
    else
    {
        lastAttemptFailed = true;
        consecutiveFailures++;
#if DEBUG_WEATHER
        Serial.print("Weather failed attempts in a row: ");
        Serial.println(consecutiveFailures);
        Serial.println("Weather retry in 30 seconds; keeping last valid data");
#endif
    }
    reportStaleTransition(millis());
}

const HourlyForecast *getHourly(size_t index)
{
    if (!hasWeather || index >= HOURLY_COUNT)
    {
        return nullptr;
    }
    return &lastWeather.hourly[index];
}

const DailyForecast *getDaily(size_t index)
{
    if (!hasWeather || index >= DAILY_COUNT)
    {
        return nullptr;
    }
    return &lastWeather.daily[index];
}

bool getCurrent(CurrentWeather &weather)
{
    if (!hasWeather)
    {
        return false;
    }

    weather.temperature = lastWeather.temperature;
    weather.apparentTemperature = lastWeather.apparentTemperature;
    weather.humidity = lastWeather.humidity;
    weather.weatherCode = lastWeather.weatherCode;
    weather.windSpeed = lastWeather.windSpeed;
    weather.windDirection = lastWeather.windDirection;
    weather.pressureMsl = lastWeather.pressureMsl;
    weather.sunrise = lastWeather.daily[0].sunrise;
    weather.sunset = lastWeather.daily[0].sunset;
    return true;
}

bool isStale()
{
    return staleAt(millis());
}

uint32_t revision()
{
    return dataRevision;
}
}
