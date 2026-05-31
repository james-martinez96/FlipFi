#include <Arduino.h>
#include <WiFi.h>
#include <cstdio>

#include "HardwareConfig.h"
#include "LEDManager.h"
#include "SerialShell.h"

void doScan() {
    Serial.println("Starting WiFi scan...");
    WiFi.scanNetworks(true, false);
}

void checkScanComplete() {
    int status = WiFi.scanComplete();
    if (status == WIFI_SCAN_RUNNING) {
        displayColor(BLUE, 30);
    } else if (status >= 0) {
        Serial.printf("\nScan complete: %d networks found\n", status);
        int bestRssi = -999;

        for (int i = 0; i < status; ++i) {
            int rssi = WiFi.RSSI(i);
            Serial.printf("%d: %s (%ddBm)\n", i + 1, WiFi.SSID(i).c_str(), rssi);
            if (rssi > bestRssi) {
                bestRssi = rssi;
            }
        }
        Serial.print("\r> ");

        if (status > 0) {
            if (bestRssi > -55) {
                displayColor(GREEN, 50);
            } else if (bestRssi > -70) {
                displayColor(YELLOW, 50);
            } else {
                displayColor(RED, 50);
            }
        } else {
            displayColor(BLUE, 50);
        }
        WiFi.scanDelete();
    }
}

void setup() {
    setupLED();

    Serial.begin(115200);
    delay(1000);

    // Serial1 init commented out
    // Serial1.begin(115200, SERIAL_8N1, UART_RX, UART_TX);
    delay(100);

    Serial.println("ESP32-S2 Hello from PlatformIO!");
    Serial.print("\r> ");
}

void loop() {
    checkScanComplete();

    // 1. Check for physical UART inputs (Serial1 blocks commented out)
    /*
    String uart = readLineFrom(Serial1);
    if (uart.length() > 0) { ... }
    */

    // 2. Check for inputs arriving from PC USB Terminal
    String cmd = readLineInteractive();

    if (cmd.length() > 0) {
        Serial.print("CMD HEX: ");
        for (size_t i = 0; i < cmd.length(); i++) {
            Serial.printf("%02X ", (uint8_t)cmd[i]);
        }
        Serial.println();

        cmd.trim();
        cmd.toUpperCase();

        if (cmd == "SCAN") {
            doScan();
        } else if (cmd == "U") {
            Serial.println("Sending 'HELLO\\r\\n' to GPIO Pin 13...");
        } else if (cmd == "LOOP") {
            Serial.println("Sending hardware loopback payload to Pin 13...");
            delay(20);
            Serial.println("FAILURE: No data detected on Pin 14. Check loopback jumper wire.");
        } else if (cmd == "HELP") {
            Serial.println("====================================================");
            Serial.println("Commands:");
            Serial.println("  SCAN  - scan WiFi networks");
            Serial.println("  U     - Send test text out through GPIO Pin 13");
            Serial.println("  LOOP  - Execute internal jumper wire test");
            Serial.println("  HELP  - show this message");
            Serial.println("====================================================");
        } else {
            Serial.println("Unknown command.");
        }
        Serial.print("\r> ");
    }
}
