# Common GNU Make rules shared by os/, boot/, app/, and tests/
#
# Expected before including this file:
#   REPO_ROOT  - path to repository root
#   BOARD      - target board name (default: host_sim)

BOARD ?= host_sim
WARN_LEVEL ?= 2
BOOT_VERSION ?= 1.0.0.0.0
APP_VERSION  ?= 1.0.0.0.0

# Optional path to arm-none-eabi toolchain bin directory (with or without trailing slash)
ARM_TOOLCHAIN_DIR ?=
ifdef ARM_TOOLCHAIN_DIR
  ARM_PREFIX := $(strip $(ARM_TOOLCHAIN_DIR))/arm-none-eabi-
else
  ARM_PREFIX := arm-none-eabi-
endif

# Cross-platform Python detection (works on Windows cmd/PowerShell/MSYS2 and Linux/macOS)
ifeq ($(OS),Windows_NT)
  PYTHON ?= python
  EXE_EXT := .exe
else
  PYTHON ?= python3
  EXE_EXT :=
endif

# Portable filesystem & output helpers (zero dependency on cmd vs sh shell differences)
MKDIR = $(PYTHON) -c "import os,sys; [os.makedirs(p, exist_ok=True) for p in sys.argv[1:]]"
RMDIR = $(PYTHON) -c "import shutil,sys; [shutil.rmtree(p, ignore_errors=True) for p in sys.argv[1:]]"
PRINT = $(PYTHON) -c "import sys; print(' '.join(sys.argv[1:]))"

# Board configuration directory
BOARD_DIR := $(REPO_ROOT)/boards/$(BOARD)
ifeq ($(wildcard $(BOARD_DIR)/board.mk),)
  $(error Unknown BOARD='$(BOARD)'. Expected $(BOARD_DIR)/board.mk)
endif

# Include board-specific toolchain, CPU flags, linker scripts, and flash sizes
include $(BOARD_DIR)/board.mk

# Build directory isolated per board
BUILD_ROOT := $(REPO_ROOT)/build/$(BOARD)
OS_LIB     := $(BUILD_ROOT)/os/libos.a

# Progressive warning profiles
WARN_L1 := -Wall
WARN_L2 := -Wall -Wextra -Wshadow -Wundef -Wstrict-prototypes -Wmissing-prototypes -Wconversion -Wsign-conversion
WARN_L3 := $(WARN_L2) -Werror

ifeq ($(WARN_LEVEL),1)
  WARN_FLAGS := $(WARN_L1)
else ifeq ($(WARN_LEVEL),3)
  WARN_FLAGS := $(WARN_L3)
else
  WARN_FLAGS := $(WARN_L2)
endif

# Base C11 compiler flags
BASE_CFLAGS := -std=c11 -g -ffunction-sections -fdata-sections $(WARN_FLAGS) $(BOARD_CFLAGS)
BASE_CFLAGS += -I$(REPO_ROOT)/shared/include -I$(REPO_ROOT)/os/include -I$(BOARD_DIR)

# Common tools
IMG_SIGN_PY    := $(REPO_ROOT)/tools/img_sign.py
SIZE_REPORT_PY := $(REPO_ROOT)/tools/size_report.py
