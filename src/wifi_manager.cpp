#include <Arduino.h>
#include <WiFi.h>

#include "secrets.h"
#include "Configs/debug_config.h"
#include "Configs/weather_config.h"
#include "wifi_manager.h"

namespace wifiManager
{
namespace
{
uint32_t lastAttemptAt = 0;
bool connecting = false;
bool wasConnected = false;
}

void begin()
{
    WiFi.mode(WIFI_STA);
    lastAttemptAt = millis() - weatherConfig::WIFI_RETRY_INTERVAL_MS;
#if DEBUG_WIFI
    Serial.println("Wi-Fi STA ready");
#endif
}

void update()
{
    const uint32_t now = millis();
    const bool connected = WiFi.status() == WL_CONNECTED;

    if (connected)
    {
        if (!wasConnected)
        {
#if DEBUG_WIFI
            Serial.print("Wi-Fi connected, IP: ");
            Serial.println(WiFi.localIP());
#endif
        }
        wasConnected = true;
        connecting = false;
        return;
    }

    if (wasConnected)
    {
#if DEBUG_WIFI
        Serial.println("Wi-Fi disconnected");
#endif
        wasConnected = false;
    }

    if (connecting && now - lastAttemptAt < weatherConfig::WIFI_CONNECT_TIMEOUT_MS)
    {
        return;
    }

    if (now - lastAttemptAt < weatherConfig::WIFI_RETRY_INTERVAL_MS)
    {
        return;
    }

    lastAttemptAt = now;
    connecting = true;
#if DEBUG_WIFI
    Serial.println("Wi-Fi connecting");
#endif
    WiFi.beginNoBlock(WIFI_SSID, WIFI_PASSWORD);
}

bool isConnected()
{
    return WiFi.status() == WL_CONNECTED;
}
}
