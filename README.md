# Flipper Zero Wi-Fi scanner

A basic firmware for esp32-s2 microcontroller.

## Overview

Wi-Fi scanner module for the flipper zero Wi-Fi dev board.
May work on other boards (not tested).

## Features

- Scanning Wi-Fi access points.
- List found networks sorted by dBm.

## Requirements

- Hardware:
    - esp32-s2
    - Flipper zero Wi-Fi Dev Board

- Software:
    - Python 3.x
    - PlatformIO
    - make

## Build
uncomment: "build_flags = -DARDUINO_USB_CDC_ON_BOOT=1"
in "platformio.ini" to enable usb serial cli

```bash
make
```

# To genrate "compile_commads.json"

```bash
pio run -t compiledb

```

## Usage
