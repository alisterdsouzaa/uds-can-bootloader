# Build the 100% MCU-independent Bootloader (libboot.a + boot image + post-build signing)

REPO_ROOT := $(abspath $(CURDIR)/..)
include $(REPO_ROOT)/mk/common.mk

BOOT_OUT_DIR := $(BUILD_ROOT)/boot
BOOT_OBJ_DIR := $(BOOT_OUT_DIR)/obj

BOOT_INC := \
	-I$(REPO_ROOT)/boot/config \
	-I$(REPO_ROOT)/boot/modules/lbt/include \
	-I$(REPO_ROOT)/boot/modules/iso_tp/include \
	-I$(REPO_ROOT)/boot/modules/uds_core/include \
	-I$(REPO_ROOT)/boot/modules/uds_security/include \
	-I$(REPO_ROOT)/boot/modules/uds_services/include \
	-I$(REPO_ROOT)/boot/modules/uds_transfer/include \
	-I$(REPO_ROOT)/boot/modules/boot_core/include

CFLAGS := $(BASE_CFLAGS) $(BOOT_INC)

BOOT_LIB_SRCS := \
	$(REPO_ROOT)/boot/config/lbt_cfg.c \
	$(REPO_ROOT)/boot/modules/lbt/src/lbt.c \
	$(REPO_ROOT)/boot/modules/iso_tp/src/iso_tp.c \
	$(REPO_ROOT)/boot/modules/uds_core/src/uds_core.c \
	$(REPO_ROOT)/boot/modules/uds_security/src/uds_security.c \
	$(REPO_ROOT)/boot/modules/uds_services/src/uds_services.c \
	$(REPO_ROOT)/boot/modules/uds_transfer/src/uds_transfer.c \
	$(REPO_ROOT)/boot/modules/boot_core/src/boot_core.c

BOOT_HOOK_SRC := $(REPO_ROOT)/boot/modules/boot_core/src/boot_hooks.c

BOOT_LIB_OBJS := $(patsubst $(REPO_ROOT)/%.c,$(BOOT_OBJ_DIR)/%.o,$(BOOT_LIB_SRCS))
BOOT_HOOK_OBJ := $(patsubst $(REPO_ROOT)/%.c,$(BOOT_OBJ_DIR)/%.o,$(BOOT_HOOK_SRC))
BOOT_LIB      := $(BOOT_OUT_DIR)/libboot.a
OS_MAIN_OBJ   := $(BUILD_ROOT)/os/os_main.o
DEPS          := $(BOOT_LIB_OBJS:.o=.d) $(BOOT_HOOK_OBJ:.o=.d)

ifeq ($(BOARD_IS_EMBEDDED),1)
  BOOT_ELF        := $(BOOT_OUT_DIR)/boot.elf
  BOOT_BIN        := $(BOOT_OUT_DIR)/boot.bin
  BOOT_HEX        := $(BOOT_OUT_DIR)/boot.hex
  BOOT_SIGNED_BIN := $(BOOT_OUT_DIR)/boot_signed.bin
  BOOT_SIGNED_HEX := $(BOOT_OUT_DIR)/boot_signed.hex
  BOOT_MAP        := $(BOOT_OUT_DIR)/boot.map
  ALL_TARGETS     := $(BOOT_LIB) $(BOOT_SIGNED_BIN) $(BOOT_SIGNED_HEX)
else
  BOOT_EXE        := $(BOOT_OUT_DIR)/boot$(EXE_EXT)
  ALL_TARGETS     := $(BOOT_LIB) $(BOOT_EXE)
endif

.PHONY: all lib clean

all: $(ALL_TARGETS)

lib: $(BOOT_LIB)

$(BOOT_LIB): $(BOOT_LIB_OBJS)
	@$(MKDIR) $(dir $@)
	$(AR) rcs $@ $(BOOT_LIB_OBJS)
	@$(PRINT) "[BOOT] Built $@ for $(BOARD)"

ifeq ($(BOARD_IS_EMBEDDED),1)
$(BOOT_ELF): $(BOOT_LIB) $(BOOT_HOOK_OBJ) $(OS_LIB) $(OS_MAIN_OBJ) $(BOOT_LD_SCRIPT)
	@$(MKDIR) $(dir $@)
	$(CC) $(BOARD_LDFLAGS) -T$(BOOT_LD_SCRIPT) -Wl,-Map,$(BOOT_MAP) -o $@ $(BOOT_HOOK_OBJ) $(OS_MAIN_OBJ) -Wl,--start-group $(BOOT_LIB) $(OS_LIB) -Wl,--end-group
	@$(PYTHON) $(SIZE_REPORT_PY) --size-tool "$(SIZE)" --name "Bootloader ($(BOARD))" --flash-max $(BOOT_FLASH_TOTAL) --ram-max $(RAM_TOTAL) $@

$(BOOT_BIN): $(BOOT_ELF)
	$(OBJCOPY) -O binary $< $@

$(BOOT_HEX): $(BOOT_ELF)
	$(OBJCOPY) -O ihex $< $@

$(BOOT_SIGNED_BIN) $(BOOT_SIGNED_HEX): $(BOOT_BIN)
	$(PYTHON) $(IMG_SIGN_PY) --input $(BOOT_BIN) --start-addr $(BOOT_START_ADDR) --partition-size $(BOOT_FLASH_TOTAL) --version $(BOOT_VERSION) --out-bin $(BOOT_SIGNED_BIN) --out-hex $(BOOT_SIGNED_HEX)
	$(PYTHON) $(IMG_SIGN_PY) --verify $(BOOT_SIGNED_BIN)
else
$(BOOT_EXE): $(BOOT_LIB) $(BOOT_HOOK_OBJ) $(OS_LIB) $(OS_MAIN_OBJ)
	@$(MKDIR) $(dir $@)
	$(CC) $(BOARD_LDFLAGS) -o $@ $(BOOT_HOOK_OBJ) $(OS_MAIN_OBJ) $(BOOT_LIB) $(OS_LIB)
	@$(PRINT) "[BOOT] Built simulator executable $@"
endif

$(BOOT_OBJ_DIR)/%.o: $(REPO_ROOT)/%.c
	@$(MKDIR) $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	@$(RMDIR) $(BOOT_OUT_DIR)

-include $(DEPS)
