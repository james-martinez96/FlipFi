#pragma once
#include <Arduino.h>

// Pins
#define UART_TX 13
#define UART_RX 14

struct RGB {
    const int pin;
    const int channel;
};

struct LedColor {
    int r;
    int g;
    int b;
};

// Declare structures so they are accessible across files
extern RGB red;
extern RGB green;
extern RGB blue;

// Colors
extern const LedColor RED;
extern const LedColor GREEN;
extern const LedColor BLUE;
extern const LedColor YELLOW;
extern const LedColor ORANGE;

// Command History
#define HISTORY_SIZE 8
extern String history[HISTORY_SIZE];
extern int historyCount;
extern int historyIndex;
