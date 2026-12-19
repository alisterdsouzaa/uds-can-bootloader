# Board definition: STM32 Nucleo-F446RE (ARM Cortex-M4F, 512 KB Flash, 128 KB SRAM)

BOARD_IS_EMBEDDED := 1
OS_PORT_DIR       := $(REPO_ROOT)/os/port/stm32_f446re

CC      := $(ARM_PREFIX)gcc
AR      := $(ARM_PREFIX)ar
OBJCOPY := $(ARM_PREFIX)objcopy
SIZE    := $(ARM_PREFIX)size

ARCH_FLAGS    := -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb
BOARD_CFLAGS  := $(ARCH_FLAGS) -Os -DBOARD_STM32_F446RE=1
BOARD_LDFLAGS := $(ARCH_FLAGS) --specs=nano.specs --specs=nosys.specs -static -Wl,--gc-sections

BOOT_LD_SCRIPT := $(BOARD_DIR)/boot.ld
APP_LD_SCRIPT  := $(BOARD_DIR)/app.ld

# Post-build signing addresses & capacities
BOOT_START_ADDR  := 0x08000000
BOOT_FLASH_TOTAL := 65536
APP_START_ADDR   := 0x08010000
APP_FLASH_TOTAL  := 458752
RAM_TOTAL        := 131072
