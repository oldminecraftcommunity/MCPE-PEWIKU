.PHONY: build-all deps configure build-client build-server run-client run-server clean

DEBUG ?= 0
BUILD_DIR := build$(if $(filter 1,$(DEBUG)),_debug,)
BUILD_TYPE := $(if $(filter 1,$(DEBUG)),Debug,Release)
CMAKE ?= cmake
JOBS ?= $(shell nproc 2>/dev/null || echo 12)

build-all: build-client build-server

deps:
	@echo "Debian/Ubuntu dependencies:"
	@echo "  sudo apt install build-essential cmake pkg-config libsdl2-dev libglew-dev libpng-dev libopenal-dev libgl-dev"

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) -DDEBUG=$(DEBUG) -DLOCAL=$(LOCAL)

build-client: configure
	@echo "Jobs: " $(JOBS)
	$(CMAKE) --build $(BUILD_DIR) --target pewiku -j $(JOBS)

build-server: configure
	@echo "Jobs:" $(JOBS)
	$(CMAKE) --build $(BUILD_DIR) --target pewiku_server -j $(JOBS)

run-client: build-client
	./$(BUILD_DIR)/handheld/src/pewiku

run-client-no-build:
	./$(BUILD_DIR)/handheld/src/pewiku

run-server: build-server
	./$(BUILD_DIR)/handheld/src/pewiku_server

clean:
	rm -rf $(BUILD_DIR)
