# Build and run PC Host Unit & Integration Tests (always runs on BOARD=host_sim)

REPO_ROOT := $(abspath $(CURDIR)/..)
BOARD     := host_sim
include $(REPO_ROOT)/mk/common.mk

TEST_OUT_DIR := $(BUILD_ROOT)/tests
TEST_OBJ_DIR := $(TEST_OUT_DIR)/obj

ifeq ($(OS),Windows_NT)
  TEST_ARTIFACT := $(TEST_OUT_DIR)/test_runner.dll
else
  TEST_ARTIFACT := $(TEST_OUT_DIR)/test_runner
endif

BOOT_LIB := $(BUILD_ROOT)/boot/libboot.a

TEST_INC := \
	-I$(REPO_ROOT)/tests \
	-I$(REPO_ROOT)/boot/config \
	-I$(REPO_ROOT)/boot/modules/lbt/include \
	-I$(REPO_ROOT)/boot/modules/iso_tp/include \
	-I$(REPO_ROOT)/boot/modules/uds_core/include \
	-I$(REPO_ROOT)/boot/modules/uds_security/include \
	-I$(REPO_ROOT)/boot/modules/uds_services/include \
	-I$(REPO_ROOT)/boot/modules/uds_transfer/include \
	-I$(REPO_ROOT)/boot/modules/boot_core/include

CFLAGS := $(BASE_CFLAGS) $(TEST_INC) $(TEST_FLAGS)

TEST_SRCS := \
	$(REPO_ROOT)/tests/test_runner.c \
	$(REPO_ROOT)/tests/test_crc32.c \
	$(REPO_ROOT)/tests/test_img_header.c \
	$(REPO_ROOT)/tests/test_lbt.c \
	$(REPO_ROOT)/tests/test_iso_tp.c \
	$(REPO_ROOT)/tests/test_uds_services.c \
	$(REPO_ROOT)/tests/test_full_flash_flow.c

TEST_OBJS := $(patsubst $(REPO_ROOT)/%.c,$(TEST_OBJ_DIR)/%.o,$(TEST_SRCS))
DEPS      := $(TEST_OBJS:.o=.d)

.PHONY: test build clean

ifeq ($(OS),Windows_NT)
test: build
	@$(PYTHON) -c "import ctypes, sys; sys.exit(ctypes.CDLL(r'$(TEST_ARTIFACT)').run_all_tests())"
else
test: build
	@$(TEST_ARTIFACT)
endif

build: $(TEST_ARTIFACT)

$(OS_LIB):
	@$(MAKE) -C $(REPO_ROOT)/os BOARD=host_sim WARN_LEVEL=$(WARN_LEVEL) all

$(BOOT_LIB): $(OS_LIB)
	@$(MAKE) -C $(REPO_ROOT)/boot BOARD=host_sim WARN_LEVEL=$(WARN_LEVEL) lib

$(TEST_ARTIFACT): $(TEST_OBJS) $(BOOT_LIB) $(OS_LIB)
	@$(MKDIR) $(dir $@)
ifeq ($(OS),Windows_NT)
	$(CC) $(BOARD_LDFLAGS) -shared -o $@ $(TEST_OBJS) $(BOOT_LIB) $(OS_LIB)
else
	$(CC) $(BOARD_LDFLAGS) -o $@ $(TEST_OBJS) $(BOOT_LIB) $(OS_LIB)
endif

$(TEST_OBJ_DIR)/%.o: $(REPO_ROOT)/%.c
	@$(MKDIR) $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	@$(RMDIR) $(TEST_OUT_DIR)

-include $(DEPS)
