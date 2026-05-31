#pragma once
#include <Arduino.h>

void redrawLine(const String& txt);
String readLineFrom(Stream& port);
String readLineInteractive();
