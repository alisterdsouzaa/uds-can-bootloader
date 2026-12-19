# Build minimal plug-and-play Demo Application + post-build signing

REPO_ROOT := $(abspath $(CURDIR)/..)
include $(REPO_ROOT)/mk/common.mk

APP_OUT_DIR := $(BUILD_ROOT)/app
APP_OBJ_DIR := $(APP_OUT_DIR)/obj

CFLAGS := $(BASE_CFLAGS) -I$(REPO_ROOT)/app/include

APP_SRCS    := $(wildcard $(REPO_ROOT)/app/src/*.c)
APP_OBJS    := $(patsubst $(REPO_ROOT)/%.c,$(APP_OBJ_DIR)/%.o,$(APP_SRCS))
OS_MAIN_OBJ := $(BUILD_ROOT)/os/os_main.o
DEPS        := $(APP_OBJS:.o=.d)

ifeq ($(BOARD_IS_EMBEDDED),1)
  APP_ELF        := $(APP_OUT_DIR)/app.elf
  APP_BIN        := $(APP_OUT_DIR)/app.bin
  APP_HEX        := $(APP_OUT_DIR)/app.hex
  APP_SIGNED_BIN := $(APP_OUT_DIR)/app_signed.bin
  APP_SIGNED_HEX := $(APP_OUT_DIR)/app_signed.hex
  APP_MAP        := $(APP_OUT_DIR)/app.map
  ALL_TARGETS    := $(APP_SIGNED_BIN) $(APP_SIGNED_HEX)
else
  APP_EXE        := $(APP_OUT_DIR)/app$(EXE_EXT)
  ALL_TARGETS    := $(APP_EXE)
endif

.PHONY: all clean

all: $(ALL_TARGETS)

ifeq ($(BOARD_IS_EMBEDDED),1)
$(APP_ELF): $(APP_OBJS) $(OS_LIB) $(OS_MAIN_OBJ) $(APP_LD_SCRIPT)
	@$(MKDIR) $(dir $@)
	$(CC) $(BOARD_LDFLAGS) -T$(APP_LD_SCRIPT) -Wl,-Map,$(APP_MAP) -o $@ $(APP_OBJS) $(OS_MAIN_OBJ) -Wl,--start-group $(OS_LIB) -Wl,--end-group
	@$(PYTHON) $(SIZE_REPORT_PY) --size-tool "$(SIZE)" --name "Demo App ($(BOARD))" --flash-max $(APP_FLASH_TOTAL) --ram-max $(RAM_TOTAL) $@

$(APP_BIN): $(APP_ELF)
	$(OBJCOPY) -O binary $< $@

$(APP_HEX): $(APP_ELF)
	$(OBJCOPY) -O ihex $< $@

$(APP_SIGNED_BIN) $(APP_SIGNED_HEX): $(APP_BIN)
	$(PYTHON) $(IMG_SIGN_PY) --input $(APP_BIN) --start-addr $(APP_START_ADDR) --partition-size $(APP_FLASH_TOTAL) --version $(APP_VERSION) --out-bin $(APP_SIGNED_BIN) --out-hex $(APP_SIGNED_HEX)
	$(PYTHON) $(IMG_SIGN_PY) --verify $(APP_SIGNED_BIN)
else
$(APP_EXE): $(APP_OBJS) $(OS_LIB) $(OS_MAIN_OBJ)
	@$(MKDIR) $(dir $@)
	$(CC) $(BOARD_LDFLAGS) -o $@ $(APP_OBJS) $(OS_MAIN_OBJ) $(OS_LIB)
	@$(PRINT) "[APP] Built simulator executable $@"
endif

$(APP_OBJ_DIR)/%.o: $(REPO_ROOT)/%.c
	@$(MKDIR) $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	@$(RMDIR) $(APP_OUT_DIR)

-include $(DEPS)
