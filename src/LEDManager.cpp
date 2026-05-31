#include "LEDManager.h"
#include "esp32-hal-ledc.h"

// Allocate the actual hardware configurations here
RGB red = {6, 0};
RGB green = {5, 1};
RGB blue = {4, 2};

const LedColor RED = {255, 0, 0};
const LedColor GREEN = {0, 255, 0};
const LedColor BLUE = {0, 0, 255};
const LedColor YELLOW = {255, 30, 0};
const LedColor ORANGE = {200, 40, 0};

const int freq = 5000;
const int resolution = 8;

void setupLED() {
    ledcSetup(red.channel, freq, resolution);
    ledcAttachPin(red.pin, red.channel);

    ledcSetup(green.channel, freq, resolution);
    ledcAttachPin(green.pin, green.channel);

    ledcSetup(blue.channel, freq, resolution);
    ledcAttachPin(blue.pin, blue.channel);

    displayColor(GREEN, 1);
}

void setBrightness(RGB color, int brightness) {
    int invertedValue = 255 - brightness;
    ledcWrite(color.channel, invertedValue);
}

void displayColor(LedColor color, int brightnessPercent) {
    if (brightnessPercent < 0) {
        brightnessPercent = 0;
    }
    if (brightnessPercent > 100) {
        brightnessPercent = 100;
    }

    float scale = brightnessPercent / 100.0f;

    setBrightness(red, int(color.r * scale));
    setBrightness(green, int(color.g * scale));
    setBrightness(blue, int(color.b * scale));
}
