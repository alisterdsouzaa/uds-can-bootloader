# Board definition: PC Host Simulator (native gcc)

BOARD_IS_EMBEDDED := 0
OS_PORT_DIR       := $(REPO_ROOT)/os/port/host_sim

CC      := gcc
AR      := ar
OBJCOPY :=
SIZE    :=

BOARD_CFLAGS  := -O0 -DBOARD_HOST_SIM=1 -I$(OS_PORT_DIR)/include
BOARD_LDFLAGS :=

BOOT_FLASH_TOTAL := 65536
APP_FLASH_TOTAL  := 458752
RAM_TOTAL        := 131072
