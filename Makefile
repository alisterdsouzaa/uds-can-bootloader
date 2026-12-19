# Top-level build orchestrator for open-uds-boot
#
# Usage:
#   make BOARD=host_sim all
#   make BOARD=host_sim test
#   make BOARD=stm32_f446re all
#   make BOARD=ti_generic all

REPO_ROOT := $(abspath $(CURDIR))
BOARD     ?= host_sim
WARN_LEVEL ?= 2

include $(REPO_ROOT)/mk/common.mk

.DEFAULT_GOAL := all
.PHONY: all os boot app test check-isolation clean clean-all help

all: os boot app

os:
	@$(MAKE) -C $(REPO_ROOT)/os BOARD=$(BOARD) WARN_LEVEL=$(WARN_LEVEL) ARM_TOOLCHAIN_DIR="$(ARM_TOOLCHAIN_DIR)" all

boot: os
	@$(MAKE) -C $(REPO_ROOT)/boot BOARD=$(BOARD) WARN_LEVEL=$(WARN_LEVEL) ARM_TOOLCHAIN_DIR="$(ARM_TOOLCHAIN_DIR)" BOOT_VERSION="$(BOOT_VERSION)" all

app: os
	@$(MAKE) -C $(REPO_ROOT)/app BOARD=$(BOARD) WARN_LEVEL=$(WARN_LEVEL) ARM_TOOLCHAIN_DIR="$(ARM_TOOLCHAIN_DIR)" APP_VERSION="$(APP_VERSION)" all

test:
	@$(MAKE) -C $(REPO_ROOT)/tests BOARD=host_sim WARN_LEVEL=$(WARN_LEVEL) test

check-isolation:
	@$(PYTHON) $(REPO_ROOT)/tools/check_isolation.py

clean:
	@$(RMDIR) $(BUILD_ROOT)
	@$(PRINT) "Cleaned build/$(BOARD)"

clean-all:
	@$(RMDIR) $(REPO_ROOT)/build
	@$(PRINT) "Cleaned all build outputs"

help:
	@$(PRINT) "open-uds-boot build targets:"
	@$(PRINT) "  make BOARD=host_sim all          - Build OS, Bootloader, and Demo App for PC simulator"
	@$(PRINT) "  make BOARD=host_sim test         - Build and run host unit/integration tests"
	@$(PRINT) "  make BOARD=stm32_f446re all      - Cross-compile and sign Boot + App for STM32F446RE"
	@$(PRINT) "  make BOARD=ti_generic all        - Cross-compile and sign Boot + App for TI template port"
	@$(PRINT) "  make check-isolation             - Verify boot/ and shared/ have zero HW/MCU includes"
	@$(PRINT) "  make BOARD=<board> clean         - Clean one board"
	@$(PRINT) "  make clean-all                   - Clean all boards"
	@$(PRINT) "Options:"
	@$(PRINT) "  WARN_LEVEL=1|2|3                 - Warning strictness (default: 2; 3 adds -Werror)"
	@$(PRINT) "  ARM_TOOLCHAIN_DIR=/path/to/bin   - Custom path to arm-none-eabi-* binaries"
