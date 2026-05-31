#include "SerialShell.h"
#include "HardwareConfig.h"

// Allocate the history variables declared in HardwareConfig.h
String history[HISTORY_SIZE];
int historyCount = 0;
int historyIndex = -1;

void redrawLine(const String& txt) {
    static int prevLen = 0;
    Serial.print("\r> ");
    Serial.print(txt);

    // Serial1 references commented out as requested previously
    /*
    while (Serial1.available()) {
        char c = Serial1.read();
        Serial.write(c);
    }
    */

    int pad = prevLen - txt.length();
    if (pad > 0) {
        for (int i = 0; i < pad; i++) {
            Serial.print(" ");
        }
        Serial.print("\r> ");
        Serial.print(txt);
    }
    prevLen = txt.length();
}

String readLineFrom(Stream& port) {
    static String line1 = "";
    while (port.available()) {
        char c = port.read();
        Serial.printf("\n[UART1 Hardware Pin Received: 0x%02X ('%c')]\n> ", (uint8_t)c,
                      (c >= 32 && c <= 126) ? c : '.');

        if (c == '\r' || c == '\n') {
            if (line1.length() == 0) {
                continue;
            }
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
            if (c == 'A') {  // UP arrow
                if (historyCount > 0) {
                    if (historyIndex < 0) {
                        historyIndex = historyCount;
                    }
                    if (historyIndex > 0) {
                        historyIndex--;
                    }
                    line = history[historyIndex];
                    redrawLine(line);
                }
            } else if (c == 'B') {  // DOWN arrow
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
                for (int i = 1; i < HISTORY_SIZE; i++) {
                    history[i - 1] = history[i];
                }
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
