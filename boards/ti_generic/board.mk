# Board definition: TI ARM Cortex-M Eval Board Template (customize once exact TI MCU is chosen)
#
# Examples to adjust ARCH_FLAGS for your exact TI LaunchPad:
#   - LP-MSPM0G3507 (Cortex-M0+):  -mcpu=cortex-m0plus -mthumb
#   - EK-TM4C123GXL (Cortex-M4F):  -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb
#   - EK-TM4C1294XL (Cortex-M4F):  -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb

BOARD_IS_EMBEDDED := 1
OS_PORT_DIR       := $(REPO_ROOT)/os/port/ti_generic

CC      := $(ARM_PREFIX)gcc
AR      := $(ARM_PREFIX)ar
OBJCOPY := $(ARM_PREFIX)objcopy
SIZE    := $(ARM_PREFIX)size

ARCH_FLAGS    := -mcpu=cortex-m4 -mthumb
BOARD_CFLAGS  := $(ARCH_FLAGS) -Os -DBOARD_TI_GENERIC=1
BOARD_LDFLAGS := $(ARCH_FLAGS) --specs=nano.specs --specs=nosys.specs -static -Wl,--gc-sections

BOOT_LD_SCRIPT := $(BOARD_DIR)/boot.ld
APP_LD_SCRIPT  := $(BOARD_DIR)/app.ld

# Default TI memory map: 256 KB Flash @ 0x00000000, 32 KB SRAM @ 0x20000000
BOOT_START_ADDR  := 0x00000000
BOOT_FLASH_TOTAL := 65536
APP_START_ADDR   := 0x00010000
APP_FLASH_TOTAL  := 196608
RAM_TOTAL        := 32768
