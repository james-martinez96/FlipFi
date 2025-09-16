#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

#define NEOPIXEL_PIN 45   // GPIO pin connected to NeoPixel data-in
#define NUM_PIXELS   1   // number of NeoPixels (often 1 on dev boards)

Adafruit_NeoPixel pixels(NUM_PIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

uint8_t pixelBrightness = 25; // Adjust brightness (0-255)

void setup() {
    Serial.begin(115200);
    delay(1000);

    pixels.begin();
    pixels.setBrightness(pixelBrightness);
    pixels.show(); // all off

    Serial.println("ESP32-S2 Hello from PlatformIO!");
}

void pulseBlue() {
    pixels.setPixelColor(0, pixels.Color(0, 0, 64));
    pixels.show();
    delay(100);
    pixels.setPixelColor(0, pixels.Color(0, 0, 0));
    pixels.show();
}

void doScan() {
    pulseBlue();
    Serial.println("Scanning WiFi...");
    int n = WiFi.scanNetworks();
    Serial.println("Scan complete");

    int bestRssi = -999;
    for (int i = 0; i < n; ++i) {
        int rssi = WiFi.RSSI(i);
        Serial.printf("%d: %s (%ddBm)\n", i + 1, WiFi.SSID(i).c_str(), rssi);
        if (rssi > bestRssi) bestRssi = rssi;
    }

    // Show best RSSI as color
    if (n > 0) {
        if (bestRssi > -55)
            pixels.setPixelColor(0, pixels.Color(0, 255, 0));
        else if (bestRssi > -70)
            pixels.setPixelColor(0, pixels.Color(255, 128, 0));
        else
            pixels.setPixelColor(0, pixels.Color(255, 0, 0));
    } else {
        pixels.setPixelColor(0, pixels.Color(0, 0, 32));
    }
    pixels.show();
    WiFi.scanDelete();
}

// Read one line from Serial
String readLine() {
    static String line;
    while (Serial.available()) {
        char c = (char)Serial.read();

        // Handle backspace (ASCII 8 or 127)
        if (c == '\b' || c == 127) {
            if (line.length() > 0) {
                line.remove(line.length() - 1);
                Serial.print("\b \b"); // move cursor back, erase, move back
            }
            continue;
        }

        // echo the character back
        Serial.print(c);

        // Enter = end of line
        if (c == '\r' || c == '\n') {
            if (line.length() == 0) continue; // ignore empty line from CR
            Serial.println(); // move to next line
            String out = line;
            line = "";
            return out;
        }

        line += c;

        // limit max length to avoid runaway
        if (line.length() > 512) line = line.substring(line.length() - 512);
    }
    return "";
}

void loop() {
    String cmd = readLine();
    if (cmd.length() == 0) return;

    cmd.trim(); // remove whitespace
    cmd.toUpperCase();

    if (cmd == "SCAN") {
        doScan();
    } else if (cmd.startsWith("BRIGHT ")) {
        int val = cmd.substring(7).toInt();
        if (val < 0) val = 0;
        if (val > 255) val = 255;
        pixelBrightness = val;
        pixels.setBrightness(pixelBrightness);
        pixels.show();
        Serial.printf("Brightness set to %d\n", pixelBrightness);
    } else {
        Serial.println("Unknown command. Use SCAN or BRIGHT <0-255>");
    }
}
