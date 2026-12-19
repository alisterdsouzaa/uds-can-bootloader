# Build os/ static library (libos.a) + os_main.o for the selected BOARD

REPO_ROOT := $(abspath $(CURDIR)/..)
include $(REPO_ROOT)/mk/common.mk

OS_OUT_DIR := $(BUILD_ROOT)/os
OS_OBJ_DIR := $(OS_OUT_DIR)/obj

SHARED_SRCS := $(REPO_ROOT)/shared/src/crc32.c
COMMON_SRCS := $(REPO_ROOT)/os/common/os_scheduler.c
PORT_SRCS   := $(wildcard $(OS_PORT_DIR)/src/*.c)
MAIN_SRC    := $(REPO_ROOT)/os/common/os_main.c

LIB_SRCS := $(SHARED_SRCS) $(COMMON_SRCS) $(PORT_SRCS)
LIB_OBJS := $(patsubst $(REPO_ROOT)/%.c,$(OS_OBJ_DIR)/%.o,$(LIB_SRCS))
MAIN_OBJ := $(OS_OUT_DIR)/os_main.o
DEPS     := $(LIB_OBJS:.o=.d) $(MAIN_OBJ:.o=.d)

CFLAGS := $(BASE_CFLAGS)

.PHONY: all clean

all: $(OS_LIB) $(MAIN_OBJ)

$(OS_LIB): $(LIB_OBJS)
	@$(MKDIR) $(dir $@)
	$(AR) rcs $@ $(LIB_OBJS)
	@$(PRINT) "[OS] Built $@ for $(BOARD)"

$(MAIN_OBJ): $(MAIN_SRC)
	@$(MKDIR) $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OS_OBJ_DIR)/%.o: $(REPO_ROOT)/%.c
	@$(MKDIR) $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	@$(RMDIR) $(OS_OUT_DIR)

-include $(DEPS)
