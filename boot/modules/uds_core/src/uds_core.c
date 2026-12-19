/**
 * @file uds_core.c
 * @brief UDS Server dispatcher & session manager skeleton — follow boot/modules/uds_core/GUIDE.md.
 */
#include "iso_tp.h"
#include "os_api.h"
#include "uds_core.h"
#include "uds_security.h"

#include <string.h>

typedef struct {
    const uds_service_entry_t *table;
    uint32_t                   table_count;

    uds_session_t session;
    uint32_t      s3_timer_ms;

    bool     reset_pending;
    uint16_t reset_timer_ms;

    bool     rx_pending;
    bool     rx_is_functional;
    uint16_t rx_len;
    uint8_t  rx_buf[ISOTP_RX_BUF_SIZE];
    uint8_t  tx_buf[ISOTP_TX_BUF_SIZE];
} uds_core_ctx_t;

static uds_core_ctx_t s_uds;

rc_t uds_core_init(const uds_service_entry_t *table, uint32_t table_count)
{
    memset(&s_uds, 0, sizeof(s_uds));
    s_uds.table       = table;
    s_uds.table_count = table_count;
    s_uds.session     = UDS_SESSION_DEFAULT;

    /* TODO(step 1): Initialize iso_tp_init(OS_CAN_BUS_0, uds_core_on_rx) and return its status. */
    return RC_OK;
}

void uds_core_on_rx(const uint8_t *data, uint16_t len, bool is_functional)
{
    /* TODO(step 2): If data != NULL, len > 0, len <= ISOTP_RX_BUF_SIZE, and !s_uds.rx_pending:
     *   - Copy request into s_uds.rx_buf, save rx_len & rx_is_functional, set rx_pending = true.
     *   - Special case: functional TesterPresent (0x3E 0x80) should reset S3 immediately even if busy! */
    UNUSED(data);
    UNUSED(len);
    UNUSED(is_functional);
}

void uds_core_poll(void)
{
    /* TODO(step 3): If !s_uds.rx_pending, return.
     *   - Clear rx_pending, reset S3 timer.
     *   - Look up req[0] (SID) in s_uds.table:
     *       * Found -> call entry->handler(...)
     *       * Not found -> uds_core_build_nrc(tx_buf, sid, UDS_NRC_SERVICE_NOT_SUPPORTED)
     *   - Pass result through uds_core_apply_func_suppression().
     *   - If resp_len != UDS_RESP_SUPPRESS && resp_len > 0 -> iso_tp_send(s_uds.tx_buf, resp_len). */
}

void uds_core_tick_1ms(void)
{
    /* TODO(step 4):
     *   - Advance iso_tp_tick_1ms().
     *   - If s_uds.session != UDS_SESSION_DEFAULT:
     *       increment s_uds.s3_timer_ms; if >= UDS_S3_SERVER_TIMEOUT_MS ->
     *       switch back to UDS_SESSION_DEFAULT and call uds_security_lock()!
     *   - If s_uds.reset_pending:
     *       decrement s_uds.reset_timer_ms; when 0 and !iso_tp_is_tx_busy() -> call os_sys_reset(). */
}

uds_session_t uds_core_get_session(void)
{
    return s_uds.session;
}

void uds_core_set_session(uds_session_t sess)
{
    s_uds.session     = sess;
    s_uds.s3_timer_ms = 0U;
}

void uds_core_reset_s3_timer(void)
{
    s_uds.s3_timer_ms = 0U;
}

void uds_core_schedule_reset(uint16_t delay_ms)
{
    s_uds.reset_pending  = true;
    s_uds.reset_timer_ms = delay_ms;
}

uint16_t uds_core_build_nrc(uint8_t *resp, uint8_t sid, uds_nrc_t nrc)
{
    resp[0] = UDS_NEG_RESP_SID;
    resp[1] = sid;
    resp[2] = (uint8_t)nrc;
    return 3U;
}

uint16_t uds_core_apply_func_suppression(const uint8_t *resp, uint16_t resp_len, bool is_functional)
{
    /* TODO(step 5): If is_functional && resp_len == 3 && resp[0] == 0x7F:
     *   return UDS_RESP_SUPPRESS ONLY for:
     *     UDS_NRC_SERVICE_NOT_SUPPORTED (0x11)
     *     UDS_NRC_SUBFUNC_NOT_SUPPORTED (0x12)
     *     UDS_NRC_REQUEST_OUT_OF_RANGE (0x31)
     *     UDS_NRC_SUBFUNC_NOT_SUPP_IN_SESSION (0x7E)
     *     UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION (0x7F)
     *   Return resp_len for all other NRCs (0x13, 0x22, 0x33, etc.)! */
    UNUSED(resp);
    UNUSED(is_functional);
    return resp_len;
}

rc_t uds_core_send_response_pending(uint8_t sid)
{
    uint8_t nrc78[3];
    (void)uds_core_build_nrc(nrc78, sid, UDS_NRC_RESPONSE_PENDING);
    return iso_tp_send(nrc78, 3U);
}
