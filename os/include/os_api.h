/**
 * @file os_api.h
 * @brief Public OS/HAL contract — the ONLY OS header boot/ and app/ should include.
 */
#ifndef OS_API_H
#define OS_API_H

#include "os_can.h"
#include "os_hooks.h"
#include "os_storage.h"
#include "platform_types.h"

/** Initialize low-level MCU/simulator hardware (called by os_scheduler_run). */
void os_port_init(void);

/** Poll hardware queues/interrupts and dispatch callbacks in cooperative context. */
void os_port_poll(void);

/** Monotonic millisecond tick counter since boot. */
uint32_t os_sys_get_tick_ms(void);

/** Perform a software MCU reset (does not return on real hardware; sets flag on host_sim). */
void os_sys_reset(void);

/**
 * Validate MCU-specific application entry plausibility (e.g., Cortex-M initial MSP in SRAM
 * and Thumb Reset_Handler inside [start_addr, start_addr + image_len)).
 */
bool os_sys_validate_app_entry(uint32_t start_addr, uint32_t image_len);

/**
 * Quiesce peripherals/interrupts and transfer execution to the application at `start_addr`.
 * Does not return on real hardware; records the jumped address on host_sim.
 */
void os_sys_jump_to_app(uint32_t start_addr);

/** Kick/refresh hardware watchdog if enabled. */
void os_sys_watchdog_kick(void);

/** Optional status LED control (index 0 = board status LED). */
void os_led_set(uint8_t led_idx, bool on);

/** Run a single cooperative scheduler iteration (useful for tests & host simulation). */
void os_scheduler_step(void);

/** Run the OS forever loop (calls os_port_init, os_app_init, then loops os_scheduler_step). */
void os_scheduler_run(void);

#endif /* OS_API_H */
