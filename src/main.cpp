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
    static unsigned long last = 0;
    // static bool on = false;
    static int brightness = 0;
    static int step = 30; // speed
    if (millis() - last > 30) {
        // on = !on;
        // if (on)
        //     pixels.setPixelColor(0, pixels.Color(0, 0, 64));
        // else
        //     pixels.setPixelColor(0, pixels.Color(0, 0, 0));
        brightness += step;
        if (brightness >= 255 || brightness <= 0) {
            step = -step;
        } 
        pixels.setPixelColor(0, pixels.Color(0, 0, brightness / 4));

        pixels.show();
        last = millis();
    }
}

void doScan() {
    Serial.println("Starting WiFi scan...");
    WiFi.scanNetworks(true, false);  // async scan, include hidden
}

// Check scan state
void checkScanComplete() {
    int status = WiFi.scanComplete();
    if (status == WIFI_SCAN_RUNNING) {
        pulseBlue();
    } else if (status >= 0) {
        Serial.printf("Scan complete: %d networks found\n", status);
        int bestRssi = -999;

        for (int i = 0; i < status; ++i) {
            int rssi = WiFi.RSSI(i);
            Serial.printf("%d: %s (%ddBm)\n", i + 1, WiFi.SSID(i).c_str(), rssi);
            if (rssi > bestRssi) bestRssi = rssi;
        }
        Serial.printf("> "); // this works
        // redrawLine("> "); // this does not

        // NeoPixel color based on strongest RSSI
        if (status > 0) {
            if (bestRssi > -55)
                pixels.setPixelColor(0, pixels.Color(0, 255, 0)); // strong = green
            else if (bestRssi > -70)
                pixels.setPixelColor(0, pixels.Color(255, 128, 0)); // medium = orange
            else
                pixels.setPixelColor(0, pixels.Color(255, 0, 0));   // weak = red
        } else {
            pixels.setPixelColor(0, pixels.Color(0, 0, 32)); // no networks = dim blue
        }
        pixels.show();

        WiFi.scanDelete(); // free memory
    }
}

// Read one line from Serial
String readLineInteractive() {
    static String line;
    static int escState = 0; // track escape sequences

    while (Serial.available()) {
        char c = (char)Serial.read();

        // Ctrl+C: cancel line completely
        // if (c == 0x03) {  // Ctrl+C (ETX)
        //     line = "";
        //     Serial.println();    // move down a line
        //     redrawLine("");      // clear prompt and redraw
        //     continue;
        // }

        // Ctrl+U: clear current input
        // if (c == 0x15) {  // Ctrl+U (NAK)
        //     line = "";
        //     redrawLine("");       // keep prompt, just empty line
        //     continue;
        // }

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
    checkScanComplete();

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
        redrawLine("> ");
    } else if (cmd == "HELP") {
        Serial.println("==============================================================");
        Serial.println("Commands:");
        Serial.println("  SCAN           - scan WiFi networks");
        Serial.println("  BRIGHT <0-255> - set NeoPixel brightness");
        Serial.println("  HELP           - show this message");
        Serial.println("==============================================================");
    } else {
        Serial.println("Unknown command. Use SCAN or BRIGHT <0-255>");
        redrawLine("> ");
    }
}
