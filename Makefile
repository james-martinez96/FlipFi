# Flipper Zero WiFi Dev Board Makefile

.PHONY: build upload monitor clean up all monitor-upload help

# Default target
all: build

# Build the project
build:
	platformio run -e flipper_wifi_devboard

# Upload to board
upload:
	platformio run -t upload -e flipper_wifi_devboard

# Open serial monitor
monitor:
	platformio device monitor --baud 115200

# Build and upload
up: build upload

# Upload and immediately open monitor
monitor-upload: upload
	@sleep 2
	platformio device monitor --baud 115200

# Clean build files
clean:
	platformio run -t clean -e flipper_wifi_devboard

# Full clean (including dependencies)
fullclean:
	rm -rf .pio

# List available serial ports
ports:
	platformio device list

# Build with verbose output
verbose:
	platformio run -v -e flipper_wifi_devboard

# Upload with verbose output
upload-verbose:
	platformio run -t upload -v -e flipper_wifi_devboard

# Erase flash completely
erase:
	platformio run -t erase -e flipper_wifi_devboard

# Show build size
size:
	platformio run -t size -e flipper_wifi_devboard

# Update PlatformIO and packages
update:
	platformio update
	platformio upgrade

# Help message
help:
	@echo "Flipper Zero WiFi Dev Board - Available targets:"
	@echo ""
	@echo "  make build           - Build the project"
	@echo "  make upload          - Upload to board"
	@echo "  make monitor         - Open serial monitor"
	@echo "  make up              - Build and upload"
	@echo "  make monitor-upload  - Upload and start monitor"
	@echo "  make clean           - Clean build files"
	@echo "  make fullclean       - Clean everything including deps"
	@echo "  make ports           - List available serial ports"
	@echo "  make verbose         - Build with verbose output"
	@echo "  make erase           - Erase flash completely"
	@echo "  make size            - Show memory usage"
	@echo "  make update          - Update PlatformIO"
	@echo "  make help            - Show this help message"
	@echo ""flipper_wifi_devboard
