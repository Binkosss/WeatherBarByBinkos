#include <Arduino.h>
#include <WiFi.h>

#include "secrets.h"
#include "weather_config.h"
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
    Serial.println("Wi-Fi STA ready");
}

void update()
{
    const uint32_t now = millis();
    const bool connected = WiFi.status() == WL_CONNECTED;

    if (connected)
    {
        if (!wasConnected)
        {
            Serial.print("Wi-Fi connected, IP: ");
            Serial.println(WiFi.localIP());
        }
        wasConnected = true;
        connecting = false;
        return;
    }

    if (wasConnected)
    {
        Serial.println("Wi-Fi disconnected");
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
    Serial.println("Wi-Fi connecting");
    WiFi.beginNoBlock(WIFI_SSID, WIFI_PASSWORD);
}

bool isConnected()
{
    return WiFi.status() == WL_CONNECTED;
}
}
