#include "display.h"
#include "config.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    -1);

void displayInit()
{
    Wire.begin(OLED_SDA, OLED_SCL);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS))
    {
        while (true)
            ;
    }

    display.clearDisplay();
    display.display();
}

void displayBoot()
{
    display.clearDisplay();

    display.setTextColor(WHITE);

    display.setTextSize(2);

    display.setCursor(20, 10);
    display.println("AI");

    display.setCursor(0, 35);
    display.println("Assistant");

    display.display();
}

void displayReady()
{
    display.clearDisplay();

    display.setTextColor(WHITE);

    display.setTextSize(2);

    display.setCursor(10, 5);
    display.println("READY");

    display.setTextSize(1);

    display.setCursor(0, 45);
    display.println("Waiting for voice");

    display.display();
}

void displayListening()
{
    display.clearDisplay();

    display.setTextColor(WHITE);

    display.setTextSize(2);

    display.setCursor(0, 10);
    display.println("LISTEN");

    display.setTextSize(1);

    display.setCursor(0, 45);
    display.println("Speak now...");

    display.display();
}

void displayThinking()
{
    display.clearDisplay();

    display.setTextColor(WHITE);

    display.setTextSize(2);

    display.setCursor(0, 10);
    display.println("THINK");

    display.setTextSize(1);

    display.setCursor(0, 45);
    display.println("Processing...");

    display.display();
}

void displaySpeaking()
{
    display.clearDisplay();

    display.setTextColor(WHITE);

    display.setTextSize(2);

    display.setCursor(0, 10);
    display.println("SPEAK");

    display.setTextSize(1);

    display.setCursor(0, 45);
    display.println("Responding...");

    display.display();
}

void displayError(String msg)
{
    display.clearDisplay();

    display.setTextColor(WHITE);

    display.setTextSize(2);

    display.setCursor(0, 0);
    display.println("ERROR");

    display.setTextSize(1);

    display.setCursor(0, 30);
    display.println(msg);

    display.display();
}

void displayWiFi(String ip)
{
    display.clearDisplay();

    display.setTextColor(WHITE);

    display.setTextSize(1);

    display.setCursor(0,0);
    display.println("WiFi Connected");

    display.setCursor(0,20);
    display.println("IP Address:");

    display.setCursor(0,35);
    display.println(ip);

    display.display();

    
}


void displayConnectingWiFi()
{
    display.clearDisplay();

    display.setTextColor(WHITE);
    display.setTextSize(1);

    display.setCursor(0, 0);
    display.println("AI Assistant");

    display.drawLine(0, 10, 127, 10, WHITE);

    display.setCursor(0, 22);
    display.println("Connecting WiFi...");

    display.display();
}