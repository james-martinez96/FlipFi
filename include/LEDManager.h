#pragma once
#include "HardwareConfig.h"

void setupLED();
void setBrightness(RGB color, int brightness);
void displayColor(LedColor color, int brightnessPercent);
