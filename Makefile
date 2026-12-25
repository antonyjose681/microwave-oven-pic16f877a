# ==============================================================================
# Microwave Oven Controller (PIC16F877A) — XC8 Firmware & Host Test Makefile
# ==============================================================================
# Usage:
#   make           - Build PIC16F877A Intel HEX image (build/microwave_oven.hex)
#   make hex       - Build PIC16F877A Intel HEX image (requires Microchip XC8)
#   make test      - Compile & run host C hardware-register test suite (GCC/Clang)
#   make sim       - Build interactive CLI microwave oven simulator (build/oven_sim)
#   make clean     - Remove all generated build artifacts
#   make info      - Display toolchain, MCU, and source file configuration
#   make help      - Show available targets
#
# Overrides:
#   make XC8="/opt/microchip/xc8/v2.46/bin/xc8-cc"
#   make MCU=16F877A OPT=-O2
#   make HOST_CC=clang test
# ==============================================================================

XC8         ?= xc8-cc
MCU         ?= 16F877A
OPT         ?= -O2
HOST_CC     ?= gcc

TARGET      := microwave_oven
BUILD_DIR   := build
OBJ_DIR     := $(BUILD_DIR)/obj
HOST_DIR    := $(BUILD_DIR)/host

INC_FLAGS   := -Iinclude
CFLAGS      := -mcpu=$(MCU) -std=c99 $(OPT) -Wall $(INC_FLAGS)
LDFLAGS     := -mcpu=$(MCU) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map

HOST_CFLAGS := -std=c99 -O2 -Wall -Wextra -Werror -Wpedantic \
               -DHOST_SIMULATION -Itests/mocks -Iinclude

APP_SRCS    := \
	src/app/main.c \
	src/app/oven_screens.c \
	src/app/isr.c

DRV_SRCS    := \
	src/drivers/clcd.c \
	src/drivers/matrix_keypad.c \
	src/drivers/timers.c

SRCS        := $(APP_SRCS) $(DRV_SRCS)
OBJS        := $(patsubst src/%.c,$(OBJ_DIR)/%.p1,$(SRCS))
HEX_FILE    := $(BUILD_DIR)/$(TARGET).hex

SIM_MOCK    := tests/mocks/pic16f877a_sim.c
TEST_BIN    := $(HOST_DIR)/test_microwave
SIM_BIN     := $(HOST_DIR)/oven_sim

ifeq ($(OS),Windows_NT)
  MKDIR_P = if not exist "$(subst /,\,$(patsubst %/,%,$(1)))" mkdir "$(subst /,\,$(patsubst %/,%,$(1)))"
  RM_RF   = if exist "$(subst /,\,$(1))" rmdir /S /Q "$(subst /,\,$(1))"
else
  MKDIR_P = mkdir -p "$(1)"
  RM_RF   = rm -rf "$(1)"
endif

.PHONY: all hex test sim clean info help

all: hex

hex: $(HEX_FILE)

$(HEX_FILE): $(OBJS)
	@$(call MKDIR_P,$(BUILD_DIR))
	$(XC8) $(LDFLAGS) -o $@ $(OBJS)
	@echo "Build complete: $@"

$(OBJ_DIR)/%.p1: src/%.c
	@$(call MKDIR_P,$(dir $@))
	$(XC8) $(CFLAGS) -c $< -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(SRCS) $(SIM_MOCK) tests/test_microwave.c
	@$(call MKDIR_P,$(HOST_DIR))
	$(HOST_CC) $(HOST_CFLAGS) $(SRCS) $(SIM_MOCK) tests/test_microwave.c -o $@

sim: $(SIM_BIN)
	@echo "Interactive simulator built: $(SIM_BIN)"
	@echo "Run with: ./$(SIM_BIN)"

$(SIM_BIN): $(SRCS) $(SIM_MOCK) tests/interactive_sim.c
	@$(call MKDIR_P,$(HOST_DIR))
	$(HOST_CC) $(HOST_CFLAGS) $(SRCS) $(SIM_MOCK) tests/interactive_sim.c -o $@

clean:
	@$(call RM_RF,$(BUILD_DIR))
	@echo "Cleaned $(BUILD_DIR)/"

info:
	@echo "Target MCU : PIC$(MCU)"
	@echo "XC8        : $(XC8)"
	@echo "XC8 Flags  : $(CFLAGS)"
	@echo "Host CC    : $(HOST_CC)"
	@echo "Output HEX : $(HEX_FILE)"
	@echo "Sources    : $(words $(SRCS)) files"

help:
	@echo "Microwave Oven Controller (PIC16F877A) Build Targets:"
	@echo "  make          Build PIC16F877A firmware ($(HEX_FILE))"
	@echo "  make hex      Build PIC16F877A firmware ($(HEX_FILE))"
	@echo "  make test     Compile & run host PIC16F877A register/FSM test suite"
	@echo "  make sim      Build interactive CLI simulator ($(SIM_BIN))"
	@echo "  make clean    Remove $(BUILD_DIR)/ artifacts"
	@echo "  make info     Display build configuration"
	@echo "  make help     Show this help message"
