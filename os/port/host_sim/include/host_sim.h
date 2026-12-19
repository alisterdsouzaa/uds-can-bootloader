/**
 * @file host_sim.h
 * @brief Test-harness control API for BOARD=host_sim (PC simulator port).
 *
 * Only tests/ should include this header — boot/ and app/ only include os_api.h.
 */
#ifndef HOST_SIM_H
#define HOST_SIM_H

#include "os_api.h"

/** Reset all simulated RAM/Flash/NVM/CAN queues/tick/events to clean power-on state. */
void host_sim_reset_all(void);

/** Simulate a software reset: clears tick/CAN/events but PRESERVES Flash, NVM, and Handover RAM! */
void host_sim_soft_reset(void);

/** Advance simulated millisecond clock by `delta_ms` ticks. */
void host_sim_advance_ms(uint32_t delta_ms);

/** Inject a CAN frame from the virtual tester into the ECU RX queue. */
rc_t host_sim_inject_can_rx(os_can_bus_t bus, const os_can_frame_t *frame);

/** Pop the oldest CAN frame transmitted by the ECU (returns false if TX queue empty). */
bool host_sim_pop_can_tx(os_can_bus_t bus, os_can_frame_t *out_frame);

/** Return number of queued TX frames waiting to be inspected by the test. */
uint32_t host_sim_tx_count(os_can_bus_t bus);

/** Load a raw 128-byte boot header into virtual OS_SD_BOOT_HEADER. */
void host_sim_load_boot_header(const uint8_t raw_header[128]);

/** Load a raw application binary (and optional trailing 128B header) into virtual OS_SD_FLASH_APP. */
rc_t host_sim_load_app_flash(uint32_t offset, const uint8_t *data, uint32_t len);

/** Check whether os_sys_reset() was called since last clear/reset. */
bool host_sim_was_reset_requested(void);

/** Return the address passed to os_sys_jump_to_app(), or 0 if not called. */
uint32_t host_sim_get_jumped_app_addr(void);

/** Clear reset/jump event flags without touching storage or ticks. */
void host_sim_clear_events(void);

/** Direct read-only inspection pointers for test assertions. */
const uint8_t *host_sim_get_app_flash_buf(void);
const uint8_t *host_sim_get_nvm_buf(void);

#endif /* HOST_SIM_H */
