/**
 * @file uds_services.c
 * @brief UDS Service Handlers skeleton — follow boot/modules/uds_services/GUIDE.md.
 */
#include "boot_core.h"
#include "img_header.h"
#include "os_api.h"
#include "uds_security.h"
#include "uds_services.h"
#include "uds_transfer.h"

#include <string.h>

/* ── Helper: build P2 / P2* 4-byte timing suffix for 0x50 positive response ─ */
static void write_session_timings(uint8_t dst[4])
{
    be16_write(&dst[0], (uint16_t)UDS_P2_SERVER_MAX_MS);                /* 1 ms resolution */
    be16_write(&dst[2], (uint16_t)(UDS_P2_STAR_SERVER_MAX_MS / 10U));   /* 10 ms resolution */
}

/* 0x10 - DiagnosticSessionControl */
static uint16_t svc_diag_session_control(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 1):
     *   - Check len == 2 -> else NRC 0x13.
     *   - Extract sub = req[1] & 0x7FU, suppress = (req[1] & 0x80U) != 0.
     *   - Default (0x01):
     *       * If transitioning from Programming -> send NRC 0x78 (unless suppress), prepare deferred 0x50 01 reset!
     *       * Else set session Default, lock security, reset transfer, return 0x50 01 <P2> <P2*> (or UDS_RESP_SUPPRESS).
     *   - Extended (0x03):
     *       * Set session Extended, lock security, reset transfer, return 0x50 03 <P2> <P2*> (or suppress).
     *   - Programming (0x02):
     *       * Reject from Default with NRC 0x7E (subFunctionNotSupportedInActiveSession)!
     *       * From Extended: require uds_security_is_unlocked(UDS_SEC_LEVEL_EXTENDED) -> else NRC 0x33!
     *       * Set session Programming, lock security, reset transfer, return 0x50 02 <P2> <P2*> (or suppress).
     *   - Any other sub -> NRC 0x12. */
    UNUSED(is_func);
    UNUSED(max_len);
    UNUSED(write_session_timings);
    return uds_core_build_nrc(resp, req[0], (len != 2U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SUBFUNC_NOT_SUPPORTED);
}

/* 0x11 - ECUReset */
static uint16_t svc_ecu_reset(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 2):
     *   - Check len == 2 -> NRC 0x13.
     *   - sub = req[1] & 0x7FU, suppress = (req[1] & 0x80U) != 0. Only HardReset (0x01) -> else NRC 0x12.
     *   - Session check: Default -> NRC 0x7F; Extended requires level 0x01, Programming requires level 0x11 -> else NRC 0x33.
     *   - If suppress -> schedule delayed reset without handover, return UDS_RESP_SUPPRESS.
     *   - Else -> boot_core_prepare_deferred_reset(HANDOVER_CMD_DEFERRED_ECU_RESET), return 3-byte NRC 0x78! */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len != 2U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_CONDITIONS_NOT_CORRECT);
}

/* 0x22 - ReadDataByIdentifier (supports single & multi-DID requests!) */
static uint16_t svc_read_data_by_id(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 3):
     *   - Check len >= 3 and ((len - 1U) % 2U == 0U) -> else NRC 0x13.
     *   - num_dids = (len - 1U) / 2U; if num_dids > UDS_READ_MAX_DIDS_PER_REQ -> NRC 0x14 (responseTooLong).
     *   - Loop over all requested DIDs, appending [DID_hi, DID_lo, data...] into resp[1..]:
     *       * 0xF186 (1 B): Active diagnostic session (uds_core_get_session())
     *       * 0xF103 & 0xF180 (17 B): 0x01 + Boot header build_time[16] from OS_SD_BOOT_HEADER (zeros if unsigned)
     *       * 0xF109 & 0xF10A (10 B): 0x01 + Boot header version (big-endian via img_version_to_uds_be)
     *       * 0xF181 (17 B): 0x01 + App header build_time[16] from OS_SD_APP_HEADER (zeros if unsigned)
     *       * 0xF189 (10 B): 0x01 + App header version (big-endian)
     *       * 0xF15B (16 B): Fingerprint read from OS_SD_NVM @ BOOT_NVM_OFF_FINGERPRINT (sanitize 0xFF -> 0x00)
     *       * 0xFF00 ( 4 B): UDS stack version constant { 0x00, 0x00, 0x00, 0x01 }
     *   - If any DID would overflow max_len -> NRC 0x14.
     *   - Ignore unsupported DIDs if >= 1 valid DID succeeded; if 0 DIDs valid -> NRC 0x31.
     *   - Set resp[0] = 0x62 and return total response length. */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len < 3U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_REQUEST_OUT_OF_RANGE);
}

/* 0x27 - SecurityAccess */
static uint16_t svc_security_access(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 4):
     *   - Check len >= 2 -> NRC 0x13.
     *   - Reject Default session -> NRC 0x7F (serviceNotSupportedInActiveSession).
     *   - sub = req[1]:
     *       * 0x01 (Seed L1) / 0x02 (Key L1): allowed ONLY in Extended session (else NRC 0x7E).
     *       * 0x11 (Seed L11) / 0x12 (Key L11): allowed ONLY in Programming session (else NRC 0x7E).
     *       * Any other sub -> NRC 0x12.
     *   - For Seed: verify len == 2 (else NRC 0x13), call uds_security_request_seed().
     *   - For Key: call uds_security_send_key(level, &req[2], (uint8_t)(len - 2U)). */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len < 2U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION);
}

/* 0x28 - CommunicationControl */
static uint16_t svc_comm_control(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 5):
     *   - Check len == 3 (SID + controlType + commType) -> NRC 0x13.
     *   - sub = req[1] & 0x7FU (allow 0x00 EnableRxAndTx, 0x01 EnableRxDisableTx -> else NRC 0x12).
     *   - Require Extended+L1 or Programming+L11 (Default -> NRC 0x7F; locked -> NRC 0x33).
     *   - Honor suppress bit (req[1] & 0x80U), else return [0x68, sub]. */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len != 3U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION);
}

/* 0x2E - WriteDataByIdentifier */
static uint16_t svc_write_data_by_id(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 6):
     *   - Check len >= 4 (SID + DID[2] + >=1 data byte) -> NRC 0x13.
     *   - Require Programming session (else NRC 0x7F) and Security Level 0x11 (else NRC 0x33).
     *   - did = be16_read(&req[1]):
     *       * 0xF15A (Write Fingerprint): check len == (3U + UDS_DID_F15A_FINGERPRINT_LEN),
     *         write to OS_SD_NVM @ BOOT_NVM_OFF_FINGERPRINT, return [0x6E, 0xF1, 0x5A].
     *       * Any other DID (including all read-only DIDs!) -> NRC 0x31 (requestOutOfRange). */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len < 4U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION);
}

/* 0x31 - RoutineControl */
static uint16_t svc_routine_control(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 7):
     *   - Check len >= 4 (SID + sub + RID[2]) -> NRC 0x13.
     *   - sub = req[1] & 0x7FU; allow StartRoutine (0x01) -> else NRC 0x12.
     *   - rid = be16_read(&req[2]):
     *       * 0x0200 (Stay in Boot): allowed in any session, call boot_core_request_stay_in_boot(), return [0x71, 0x01, 0x02, 0x00, 0x00].
     *       * 0x0203 (Check Programming Preconditions): Extended or Programming (else NRC 0x7F), return [0x71, 0x01, 0x02, 0x03].
     *       * 0xFF00 (Erase Memory): Programming + L11, len == 12 (RID + 4B addr + 4B size),
     *         send NRC 0x78 first (uds_core_send_response_pending(0x31)), call uds_transfer_erase_memory().
     *       * 0x0202 (Check Memory): Programming + L11, len == 16 (RID + 4B addr + 4B size + 4B crc32),
     *         call uds_transfer_check_memory(), return [0x71, 0x01, 0x02, 0x02, valid ? 0x00 : 0x01].
     *       * 0xFF01 (Check Programming Dependencies): Programming + L11, call uds_transfer_check_dependencies().
     *       * Unknown RID -> NRC 0x31. */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len < 4U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_REQUEST_OUT_OF_RANGE);
}

/* 0x34 - RequestDownload */
static uint16_t svc_request_download(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 8):
     *   - Require Programming session (NRC 0x7F) + Level 0x11 (NRC 0x33).
     *   - Check len == 11 (SID + dataFmt + addrLenFmt + 4B addr + 4B size) -> NRC 0x13.
     *   - Call uds_transfer_request_download(req[1], req[2], be32_read(&req[3]), be32_read(&req[7]), &max_blk).
     *   - Positive response: [0x74, 0x20, max_blk_hi, max_blk_lo] (0x20 = 2-byte lengthFormatIdentifier). */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len < 7U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION);
}

/* 0x36 - TransferData */
static uint16_t svc_transfer_data(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 9):
     *   - Require Programming session (NRC 0x7F) + Level 0x11 (NRC 0x33).
     *   - Check len >= 3 (SID + BSC + >=1 data byte) -> NRC 0x13.
     *   - Call uds_transfer_data(req[1], &req[2], (uint16_t)(len - 2U)).
     *   - Positive response: [0x76, req[1]]. */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len < 3U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION);
}

/* 0x37 - RequestTransferExit */
static uint16_t svc_request_transfer_exit(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 10):
     *   - Require Programming session (NRC 0x7F) + Level 0x11 (NRC 0x33).
     *   - Check len == 1 -> NRC 0x13.
     *   - Call uds_transfer_exit(). Positive response: [0x77]. */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len != 1U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION);
}

/* 0x3E - TesterPresent */
static uint16_t svc_tester_present(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 11):
     *   - Check len == 2 -> NRC 0x13.
     *   - sub = req[1] & 0x7FU; only 0x00 is valid -> else NRC 0x12.
     *   - uds_core_reset_s3_timer();
     *   - If (req[1] & 0x80U) != 0 -> return UDS_RESP_SUPPRESS; else return [0x7E, 0x00]. */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len != 2U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SUBFUNC_NOT_SUPPORTED);
}

/* 0x85 - ControlDTCSetting */
static uint16_t svc_ctrl_dtc_setting(const uint8_t *req, uint16_t len, bool is_func, uint8_t *resp, uint16_t max_len)
{
    /* TODO(step 12):
     *   - Check len == 2 or len == 5 (SID + sub + optional 3-byte DTCSettingControlOptionRecord) -> NRC 0x13.
     *   - sub = req[1] & 0x7FU; allow 0x01 (ON) or 0x02 (OFF) -> else NRC 0x12.
     *   - Require Extended+L1 or Programming+L11 (Default -> NRC 0x7F; locked -> NRC 0x33).
     *   - Honor suppress bit, else return [0xC5, sub]. */
    UNUSED(is_func);
    UNUSED(max_len);
    return uds_core_build_nrc(resp, req[0], (len < 2U) ? UDS_NRC_INCORRECT_MSG_LEN : UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION);
}

static const uds_service_entry_t s_service_table[] = {
    { UDS_SID_DIAG_SESSION_CTRL, svc_diag_session_control  },
    { UDS_SID_ECU_RESET,         svc_ecu_reset             },
    { UDS_SID_READ_DATA_BY_ID,   svc_read_data_by_id       },
    { UDS_SID_SECURITY_ACCESS,   svc_security_access       },
    { UDS_SID_COMM_CONTROL,      svc_comm_control          },
    { UDS_SID_WRITE_DATA_BY_ID,  svc_write_data_by_id      },
    { UDS_SID_ROUTINE_CONTROL,   svc_routine_control       },
    { UDS_SID_REQUEST_DOWNLOAD,  svc_request_download      },
    { UDS_SID_TRANSFER_DATA,     svc_transfer_data         },
    { UDS_SID_REQUEST_XFER_EXIT, svc_request_transfer_exit },
    { UDS_SID_TESTER_PRESENT,    svc_tester_present        },
    { UDS_SID_CTRL_DTC_SETTING,  svc_ctrl_dtc_setting      }
};

const uds_service_entry_t *uds_services_get_table(uint32_t *count_out)
{
    if (count_out != NULL) {
        *count_out = (uint32_t)(sizeof(s_service_table) / sizeof(s_service_table[0]));
    }
    return s_service_table;
}
