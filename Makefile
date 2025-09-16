build:
	platformio run

upload:
	platformio run -t upload -e adafruit_metro_esp32s2

monitor:
	platformio device monitor --baud 115200

up:
	platformio run
	platformio run -t upload -e adafruit_metro_esp32s2
