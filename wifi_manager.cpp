#include "wifi_manager.h"
#include "display.h"

#include <WiFi.h>

const char *ssid = "1*9";
const char *password = "111111111";

void wifiConnect()
{
    displayConnectingWiFi();

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
    }
}

bool wifiConnected()
{
    return WiFi.status() == WL_CONNECTED;
}

String getIPAddress()
{
    return WiFi.localIP().toString();
}