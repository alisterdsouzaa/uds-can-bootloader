/**
 * @file boot_core.c
 * @brief Bootloader state machine skeleton — follow boot/modules/boot_core/GUIDE.md.
 */
#include "boot_core.h"
#include "crc32.h"
#include "img_header.h"
#include "iso_tp.h"
#include "lbt.h"
#include "os_api.h"
#include "uds_core.h"
#include "uds_security.h"
#include "uds_services.h"
#include "uds_transfer.h"

#include <string.h>

static boot_state_t s_state                = BOOT_STATE_INIT;
static uint32_t     s_stay_in_boot_ms      = 0U;
static bool         s_stay_in_boot_req     = false;
static uint32_t     s_validated_app_addr   = 0U;

void boot_core_init(void)
{
    uint32_t svc_count = 0U;
    const uds_service_entry_t *svc_table = uds_services_get_table(&svc_count);

    s_state              = BOOT_STATE_INIT;
    s_stay_in_boot_ms    = BOOT_STAY_IN_BOOT_MS;
    s_stay_in_boot_req   = false;
    s_validated_app_addr = 0U;

    uds_security_init(NULL);
    uds_transfer_init();
    (void)uds_core_init(svc_table, svc_count);

    /* TODO(step 1): Read handover_record_t from OS_SD_HANDOVER and check handover_is_valid(&rec):
     *   - Always clear OS_SD_HANDOVER immediately after consuming so it cannot trigger a reset loop!
     *   - HANDOVER_CMD_ENTER_PROG_SESSION:
     *       set UDS_SESSION_PROGRAMMING, send deferred positive response [0x50, 0x02, P2, P2*],
     *       set s_state = BOOT_STATE_RUNNING_UDS (skip Stay-in-Boot & App jump!).
     *   - HANDOVER_CMD_STAY_IN_BOOT:
     *       set s_state = BOOT_STATE_RUNNING_UDS.
     *   - HANDOVER_CMD_DEFERRED_ECU_RESET:
     *       send deferred positive response [0x51, 0x01], then proceed to WAIT_STAY_IN_BOOT.
     *   - HANDOVER_CMD_DEFERRED_DEFAULT_SESSION:
     *       send deferred positive response [0x50, 0x01, P2, P2*], then proceed to WAIT_STAY_IN_BOOT.
     *   - Otherwise (cold boot):
     *       set s_state = BOOT_STATE_WAIT_STAY_IN_BOOT. */
    s_state = BOOT_STATE_RUNNING_UDS;
}

void boot_core_tick_1ms(void)
{
    uds_core_tick_1ms();
    uds_security_tick_1ms();

    /* TODO(step 2): If s_state == BOOT_STATE_WAIT_STAY_IN_BOOT && s_stay_in_boot_ms > 0 -> decrement s_stay_in_boot_ms. */
}

void boot_core_runnable_idle(void)
{
    /* Always service UDS so Stay-in-Boot (0x31 01 02 00) can arrive during the startup window. */
    uds_core_poll();

    /* TODO(step 3): Drive the Boot FSM:
     *   - BOOT_STATE_WAIT_STAY_IN_BOOT:
     *       * If s_stay_in_boot_req -> s_state = BOOT_STATE_RUNNING_UDS.
     *       * Else if s_stay_in_boot_ms == 0 && !iso_tp_is_tx_busy() -> s_state = BOOT_STATE_CHECK_APP.
     *   - BOOT_STATE_CHECK_APP:
     *       * If boot_core_validate_app(&s_validated_app_addr) -> s_state = BOOT_STATE_JUMP_TO_APP.
     *       * Else -> s_state = BOOT_STATE_RUNNING_UDS (safe fallback: never brick!).
     *   - BOOT_STATE_JUMP_TO_APP:
     *       * os_sys_jump_to_app(s_validated_app_addr).
     *   - BOOT_STATE_RUNNING_UDS:
     *       * Stay in UDS diagnostic/flashing mode; toggle LED slowly to indicate bootloader active. */
    (void)s_stay_in_boot_ms;
    (void)s_stay_in_boot_req;
    (void)s_validated_app_addr;
}

void boot_core_request_stay_in_boot(void)
{
    s_stay_in_boot_req = true;
    if (s_state == BOOT_STATE_WAIT_STAY_IN_BOOT) {
        s_state = BOOT_STATE_RUNNING_UDS;
    }
}

bool boot_core_validate_app(uint32_t *app_start_addr_out)
{
    /* TODO(step 4):
     *   1. Read 128 bytes from OS_SD_APP_HEADER via os_storage_read().
     *   2. Call img_header_validate_raw(raw, &hdr) -> checks magic & header_crc32.
     *   3. Validate [hdr.startup.start_addr, hdr.startup.image_len) lies inside the default LBT app block
     *      and ends before the startup signature block (<= partition_size - 32).
     *   4. Compute streaming IEEE CRC-32 over [0, hdr.startup.image_len) using os_storage_read(OS_SD_FLASH_APP, chunk[256], ...)
     *      and verify computed == hdr.startup.image_crc32.
     *   5. Call os_sys_validate_app_entry(hdr.startup.start_addr, hdr.startup.image_len).
     *   6. If all pass, write *app_start_addr_out = hdr.startup.start_addr and return true! */
    UNUSED(app_start_addr_out);
    return false;
}

rc_t boot_core_prepare_deferred_reset(handover_cmd_t cmd)
{
    /* TODO(step 5):
     *   1. Build handover_record_t with rec.cmd = (uint8_t)cmd, call handover_seal(&rec).
     *   2. Write to OS_SD_HANDOVER via os_storage_write(OS_SD_HANDOVER, 0, (const uint8_t *)&rec, sizeof(rec)).
     *   3. Call uds_core_schedule_reset(UDS_DELAYED_RESET_MS) so NRC 0x78 finishes transmitting before reset. */
    UNUSED(cmd);
    return RC_ERR_UNSUPPORTED;
}

boot_state_t boot_core_get_state(void)
{
    return s_state;
}
