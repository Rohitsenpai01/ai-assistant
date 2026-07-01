#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>

void displayInit();

void displayBoot();

void displayReady();

void displayListening();

void displayThinking();

void displaySpeaking();

void displayError(String msg);

void displayWiFi(String ip);

void displayConnectingWiFi();

#endif