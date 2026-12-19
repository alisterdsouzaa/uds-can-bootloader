/**
 * @file boot_core.h
 * @brief Top-level Bootloader State Machine (INIT -> WAIT_STAY_IN_BOOT -> CHECK_APP -> RUNNING_UDS / JUMP_TO_APP).
 */
#ifndef BOOT_CORE_H
#define BOOT_CORE_H

#include "handover.h"
#include "platform_types.h"

typedef enum {
    BOOT_STATE_INIT = 0,
    BOOT_STATE_WAIT_STAY_IN_BOOT,
    BOOT_STATE_CHECK_APP,
    BOOT_STATE_RUNNING_UDS,
    BOOT_STATE_JUMP_TO_APP
} boot_state_t;

/** Initialize bootloader modules (UDS, Security, Transfer) and inspect OS_SD_HANDOVER mailbox. */
void boot_core_init(void);

/** 1 ms periodic tick: advances Stay-in-Boot window, UDS S3, ISO-TP, and SecurityAccess timers. */
void boot_core_tick_1ms(void);

/** Background cooperative runnable: drives boot FSM and UDS request polling. */
void boot_core_runnable_idle(void);

/** Called by UDS Routine 0x31 01 02 00 to cancel auto-boot and stay in bootloader UDS mode. */
void boot_core_request_stay_in_boot(void);

/** Validate application header + streaming CRC-32 + MCU entry plausibility (returns true if bootable). */
bool boot_core_validate_app(uint32_t *app_start_addr_out);

/** Write a sealed handover command to OS_SD_HANDOVER and schedule a delayed MCU reset. */
rc_t boot_core_prepare_deferred_reset(handover_cmd_t cmd);

/** Inspect current FSM state (useful for unit tests and status LEDs). */
boot_state_t boot_core_get_state(void);

#endif /* BOOT_CORE_H */
