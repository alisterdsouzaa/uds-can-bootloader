/**
 * @file uds_core.h
 * @brief UDS Server dispatcher, session/S3 timer manager, and response/suppression helpers.
 */
#ifndef BOOT_UDS_CORE_H
#define BOOT_UDS_CORE_H

#include "uds_cfg.h"
#include "uds_types.h"

/** Special return length indicating "suppress response (send nothing on CAN)". */
#define UDS_RESP_SUPPRESS (0xFFFFU)

/**
 * Service handler callback signature.
 *
 * @param req           Incoming request bytes (req[0] = SID).
 * @param req_len       Request byte length (>= 1).
 * @param is_functional True if received on functional broadcast CAN ID.
 * @param resp          Output response buffer (capacity `resp_max`).
 * @param resp_max      Maximum response bytes available.
 * @return Number of bytes written to `resp`, or UDS_RESP_SUPPRESS to send nothing.
 */
typedef uint16_t (*uds_service_fn_t)(const uint8_t *req,
                                     uint16_t       req_len,
                                     bool           is_functional,
                                     uint8_t       *resp,
                                     uint16_t       resp_max);

typedef struct {
    uint8_t          sid;
    uds_service_fn_t handler;
} uds_service_entry_t;

/** Initialize UDS server with a table of service handlers (and connect it to iso_tp). */
rc_t uds_core_init(const uds_service_entry_t *table, uint32_t table_count);

/** Queue a complete reassembled request from ISO-TP for processing in idle context. */
void uds_core_on_rx(const uint8_t *data, uint16_t len, bool is_functional);

/** Process pending UDS request (called from os_app_runnable_idle). */
void uds_core_poll(void);

/** 1 ms periodic tick: advances S3 session timeout and delayed reset timer. */
void uds_core_tick_1ms(void);

/** Session state accessors & S3 timer reset. */
uds_session_t uds_core_get_session(void);
void          uds_core_set_session(uds_session_t sess);
void          uds_core_reset_s3_timer(void);

/** Schedule a delayed software reset (lets NRC 0x78 finish transmitting on CAN first). */
void uds_core_schedule_reset(uint16_t delay_ms);

/** Helper: build a 3-byte negative response [0x7F, sid, nrc] in `resp`. */
uint16_t uds_core_build_nrc(uint8_t *resp, uint8_t sid, uds_nrc_t nrc);

/**
 * ISO 14229-1 functional negative response suppression filter.
 * Suppresses ONLY NRCs 0x11, 0x12, 0x31, 0x7E, 0x7F when `is_functional == true`.
 */
uint16_t uds_core_apply_func_suppression(const uint8_t *resp, uint16_t resp_len, bool is_functional);

/** Immediately transmit a 3-byte NRC 0x78 (ResponsePending) frame via ISO-TP. */
rc_t uds_core_send_response_pending(uint8_t sid);

#endif /* BOOT_UDS_CORE_H */
