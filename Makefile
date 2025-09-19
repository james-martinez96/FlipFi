build:
	platformio run

upload:
	platformio run -t upload -e flipper_wifi_devboard

monitor:
	platformio device monitor --baud 115200

up:
	platformio run
	platformio run -t upload -e flipper_wifi_devboard
