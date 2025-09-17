#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

#define NEOPIXEL_PIN 45   // GPIO pin connected to NeoPixel data-in
#define NUM_PIXELS   1   // number of NeoPixels (often 1 on dev boards)

Adafruit_NeoPixel pixels(NUM_PIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

uint8_t pixelBrightness = 25; // Adjust brightness (0-255)

// Command History
#define HISTORY_SIZE 8
String history[HISTORY_SIZE];
int historyCount = 0;
int historyIndex = -1;

// Redraw input line cleanly
void redrawLine(const String &txt) {
    static int prevLen = 0;

    Serial.print("\r> ");
    Serial.print(txt);

    int pad = prevLen - txt.length();
    if (pad > 0) {
        for (int i = 0; i < pad; i++) Serial.print(" ");
        Serial.print("\r> ");
        Serial.print(txt);
    }

    prevLen = txt.length();
}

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
    Serial.println("\nScanning WiFi...\n");
    int n = WiFi.scanNetworks();
    Serial.println("Scan complete:\n");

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
String readLineInteractive() {
    static String line;
    static int escState = 0; // track escape sequences

    while (Serial.available()) {
        char c = (char)Serial.read();

        if (escState == 1) { // got ESC
            if (c == '[') {
                escState = 2;
                continue;
            }
            escState = 0;
        } else if (escState == 2) { // CSI
            if (c == 'A') { // UP arrow
                if (historyCount > 0) {
                    if (historyIndex < 0) historyIndex = historyCount;
                    if (historyIndex > 0) historyIndex--;
                    line = history[historyIndex];
                    redrawLine(line);
                }
            } else if (c == 'B') { // DOWN arrow
                if (historyCount > 0) {
                    if (historyIndex >= 0 && historyIndex < historyCount - 1) {
                        historyIndex++;
                        line = history[historyIndex];
                    } else {
                        historyIndex = -1;
                        line = "";
                    }
                    redrawLine(line);
                }
            }
            escState = 0;
            continue;
        }

        if (c == 27) { // ESC
            escState = 1;
            continue;
        }

        if (c == '\b' || c == 127) { // Backspace
            if (line.length() > 0) {
                line.remove(line.length() - 1);
                Serial.print("\b \b");
            }
            continue;
        }

        if (c == '\r' || c == '\n') { // Enter
            if (line.length() == 0) {
                Serial.print("\r> ");
                continue;
            }
            Serial.println();
            String out = line;

            // store in history
            if (historyCount < HISTORY_SIZE) {
                history[historyCount++] = out;
            } else {
                for (int i = 1; i < HISTORY_SIZE; i++) history[i - 1] = history[i];
                history[HISTORY_SIZE - 1] = out;
            }
            historyIndex = -1;
            line = "";
            return out;
        }

        // Normal char
        line += c;
        Serial.print(c);
    }
    return "";
}

void loop() {
    String cmd = readLineInteractive();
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
    } else if (cmd == "HELP") {
        Serial.println("Commands:");
        Serial.println("  SCAN           - scan WiFi networks");
        Serial.println("  BRIGHT <0-255> - set NeoPixel brightness");
        Serial.println("  HELP           - show this message");
    } else {
        Serial.println("Unknown command. Use SCAN or BRIGHT <0-255>");
    }
}
