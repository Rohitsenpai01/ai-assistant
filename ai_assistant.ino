#include "display.h"
#include "wifi_manager.h"

void setup()
{
    displayInit();

    displayBoot();

    delay(1500);

    wifiConnect();

    if (wifiConnected())
    {
        displayWiFi(getIPAddress());
    }
    else
    {
        displayError("WiFi Failed");
    }
}

void loop()
{

}