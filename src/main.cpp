#include <Arduino.h>
#include <WiFi.h>

#include <cstdio>

#include "HardwareSerial.h"
#include "USBCDC.h"
#include "esp32-hal-ledc.h"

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

// Define hardware pins
RGB red = {6, 0};
RGB green = {5, 1};
RGB blue = {4, 2};

// Define reusable color constants
const LedColor RED = {255, 0, 0};
const LedColor GREEN = {0, 255, 0};
const LedColor BLUE = {0, 0, 255};
const LedColor YELLOW = {255, 30, 0};
const LedColor ORANGE = {200, 40, 0};

const int freq = 5000;
const int resolution = 8;  // 8-bit resolution (0-255)

// Command History
#define HISTORY_SIZE 8
String history[HISTORY_SIZE];
int historyCount = 0;
int historyIndex = -1;

// Redraw input line cleanly
void redrawLine(const String& txt) {
	static int prevLen = 0;

	Serial.print("\r> ");
	Serial.print(txt);

	// FIX: Read incoming UART data cleanly without echoing it back into an
	// infinite loop
	// while (Serial1.available()) {
	//     char c = Serial1.read();
	//     Serial.write(c);
	// }

	int pad = prevLen - txt.length();
	if (pad > 0) {
		for (int i = 0; i < pad; i++) Serial.print(" ");
		Serial.print("\r> ");
		Serial.print(txt);
	}

	prevLen = txt.length();
}

void setBrightness(RGB color, int brightness) {
	int invertedValue = 255 - brightness;  // Invert for Common Anode LED
	ledcWrite(color.channel, invertedValue);
}

void displayColor(LedColor color, int brightnessPercent) {
	if (brightnessPercent < 0) brightnessPercent = 0;
	if (brightnessPercent > 100) brightnessPercent = 100;

	float scale = brightnessPercent / 100.0f;

	setBrightness(red, int(color.r * scale));
	setBrightness(green, int(color.g * scale));
	setBrightness(blue, int(color.b * scale));
}

void setupLED() {
	ledcSetup(red.channel, freq, resolution);
	ledcAttachPin(red.pin, red.channel);

	ledcSetup(green.channel, freq, resolution);
	ledcAttachPin(green.pin, green.channel);

	ledcSetup(blue.channel, freq, resolution);
	ledcAttachPin(blue.pin, blue.channel);

	displayColor(GREEN, 1);
}

void setup() {
	setupLED();

	Serial.begin(115200);
	delay(1000);

	// Initialize hardware UART Matrix routing explicitly
	// Serial1.begin(115200, SERIAL_8N1, UART_RX, UART_TX);
	delay(100);
	// Serial1.print("UART READY\r\n");

	Serial.println("ESP32-S2 Hello from PlatformIO!");
	Serial.print("\r> ");
}

void doScan() {
	Serial.println("Starting WiFi scan...");
	WiFi.scanNetworks(true, false);	 // async scan, include hidden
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
			Serial.printf("%d: %s (%ddBm)\n", i + 1,
				      WiFi.SSID(i).c_str(), rssi);
			if (rssi > bestRssi) bestRssi = rssi;
		}
		Serial.print("\r> ");

		if (status > 0) {
			if (bestRssi > -55)
				displayColor(GREEN, 50);
			else if (bestRssi > -70)
				displayColor(YELLOW, 50);
			else
				displayColor(RED, 50);
		} else {
			displayColor(BLUE, 50);
		}
		WiFi.scanDelete();  // free memory
	}
}

String readLineFrom(Stream& port) {
	static String line1 = "";

	while (port.available()) {
		char c = port.read();

		// Print deep debug directly to the PC console
		Serial.printf(
		    "\n[UART1 Hardware Pin Received: 0x%02X ('%c')]\n> ",
		    (uint8_t)c, (c >= 32 && c <= 126) ? c : '.');

		if (c == '\r' || c == '\n') {
			if (line1.length() == 0) continue;
			String out = line1;
			line1 = "";
			return out;
		}

		if (line1.length() < 64) {
			line1 += c;
		}
	}
	return "";
}

String readLineInteractive() {
	static String line = "";
	static int escState = 0;

	while (Serial.available()) {
		char c = (char)Serial.read();

		if (escState == 1) {
			if (c == '[') {
				escState = 2;
				continue;
			}
			escState = 0;
		} else if (escState == 2) {
			if (c == 'A') {	 // UP arrow
				if (historyCount > 0) {
					if (historyIndex < 0)
						historyIndex = historyCount;
					if (historyIndex > 0) historyIndex--;
					line = history[historyIndex];
					redrawLine(line);
				}
			} else if (c == 'B') {	// DOWN arrow
				if (historyCount > 0) {
					if (historyIndex >= 0 &&
					    historyIndex < historyCount - 1) {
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

		if (c == 27) {
			escState = 1;
			continue;
		}

		if (c == '\b' || c == 127) {
			if (line.length() > 0) {
				line.remove(line.length() - 1);
				Serial.print("\b \b");
			}
			continue;
		}

		if (c == '\r' || c == '\n') {
			if (line.length() == 0) {
				Serial.print("\r> ");
				continue;
			}
			Serial.println();
			String out = line;

			if (historyCount < HISTORY_SIZE) {
				history[historyCount++] = out;
			} else {
				for (int i = 1; i < HISTORY_SIZE; i++)
					history[i - 1] = history[i];
				history[HISTORY_SIZE - 1] = out;
			}
			historyIndex = -1;
			line = "";
			return out;
		}

		line += c;
		Serial.print(c);
	}
	return "";
}

void loop() {
	checkScanComplete();

	// 1. Check for inputs arriving on physical GPIO pins 13 & 14
	// String uart = readLineFrom(Serial1);
	// if (uart.length() > 0) {
	//     Serial.print("\nUART1 Received Command: ");
	//     Serial.println(uart);
	//
	//     uart.trim();
	//     uart.toUpperCase();
	//
	//     if (uart == "SCAN") {
	//         Serial1.print("Scanning...\r\n");
	//         doScan();
	//     } else if (uart == "PING") {
	//         Serial1.print("PONG\r\n");
	//     }
	//     Serial.print("\r> ");
	// }

	// 2. Check for inputs arriving from PC USB Terminal
	String cmd = readLineInteractive();

	// FIX: Only process shell commands if a complete line was submitted!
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
			Serial.println(
			    "Sending 'HELLO\\r\\n' to GPIO Pin 13...");
			// Serial1.print("HELLO\r\n");
		} else if (cmd == "LOOP") {
			Serial.println(
			    "Sending hardware loopback payload to Pin 13...");
			// Serial1.print("LOOPBACK\n");

			// Give it a tiny moment to let the hardware serialize
			// the bits
			delay(20);

			// if (Serial1.available()) {
			//     Serial.println(
			//         "SUCCESS: UART is receiving data back on "
			//         "Pin 14!");
			// } else {
			Serial.println(
			    "FAILURE: No data detected on Pin 14. "
			    "Check loopback jumper wire.");
			// }
		} else if (cmd == "HELP") {
			Serial.println(
			    "=================================================="
			    "==");
			Serial.println("Commands:");
			Serial.println("  SCAN  - scan WiFi networks");
			Serial.println(
			    "  U     - Send test text out through GPIO Pin 13");
			Serial.println(
			    "  LOOP  - Execute internal jumper wire test");
			Serial.println("  HELP  - show this message");
			Serial.println(
			    "=================================================="
			    "==");
		} else {
			Serial.println("Unknown command.");
		}
		Serial.print("\r> ");
	}
}
