/**
 * @file uds_cfg.h
 * @brief Protocol-level UDS and ISO-TP configuration (100% MCU-independent).
 */
#ifndef BOOT_UDS_CFG_H
#define BOOT_UDS_CFG_H

/* ── Standard 11-bit CAN Diagnostic IDs (ISO 15765-4 defaults, change as needed) ── */
#define UDS_CAN_ID_PHYS_REQ         (0x7E0UL) /**< Tester -> ECU physical request */
#define UDS_CAN_ID_FUNC_REQ         (0x7DFUL) /**< Tester -> All ECUs functional broadcast */
#define UDS_CAN_ID_PHYS_RESP        (0x7E8UL) /**< ECU -> Tester physical response */

/* ── ISO-TP (ISO 15765-2) Parameters ─────────────────────────────────────── */
#define ISOTP_RX_BUF_SIZE           (4095U)
#define ISOTP_TX_BUF_SIZE           (4095U)
#define ISOTP_N_BS_TIMEOUT_MS       (150U)    /**< Wait for Flow Control after FF / block end */
#define ISOTP_N_CR_TIMEOUT_MS       (150U)    /**< Wait for next Consecutive Frame */
#define ISOTP_BLOCK_SIZE            (16U)     /**< BS advertised in our FC frames (0 = unlimited) */
#define ISOTP_STMIN_MS              (1U)      /**< STmin advertised in our FC frames (ms) */
#define ISOTP_TX_PAD_BYTE           (0xAAU)   /**< Classic CAN 8-byte frame padding byte */

/* ── UDS (ISO 14229-1) Timing Parameters ─────────────────────────────────── */
#define UDS_P2_SERVER_MAX_MS        (50U)     /**< Normal response deadline (1 ms resolution) */
#define UDS_P2_STAR_SERVER_MAX_MS   (4000U)   /**< Extended deadline after NRC 0x78 (10 ms res.) */
#define UDS_S3_SERVER_TIMEOUT_MS    (5000U)   /**< Non-default session inactivity timeout */
#define UDS_PENDING_RESEND_MS       (2000U)   /**< Periodic NRC 0x78 refresh interval */
#define UDS_DELAYED_RESET_MS        (30U)     /**< Delay before MCU reset so NRC 0x78 exits CAN TX */

/* ── Bootloader Behavior ─────────────────────────────────────────────────── */
#define BOOT_STAY_IN_BOOT_MS        (50U)     /**< Startup window listening for 0x31 01 02 00 */

/* ── SecurityAccess (0x27) Configuration ─────────────────────────────────── */
#define UDS_SEC_SEED_LEN            (8U)
#define UDS_SEC_KEY_LEN             (8U)
#define UDS_SEC_MAX_ATTEMPTS        (3U)
#define UDS_SEC_LOCKOUT_DELAY_MS    (10000U)  /**< 10 s lockout after exceeding attempts */

/* ── Transfer (0x34 / 0x36 / 0x37) Configuration ─────────────────────────── */
#define UDS_TRANSFER_MAX_BLOCK_LEN  (2U + 1024U) /**< SID(1) + BSC(1) + 1024 data bytes */
#define UDS_TRANSFER_DATA_FMT_ID    (0x00U)      /**< Uncompressed, unencrypted */
#define UDS_TRANSFER_ADDR_LEN_FMT   (0x44U)      /**< 4-byte address + 4-byte length */

/* ── Standard DIDs & NVM Layout ──────────────────────────────────────────── */
#define UDS_READ_MAX_DIDS_PER_REQ   (16U)
#define UDS_DID_F15A_FINGERPRINT_LEN (16U)       /**< Demo fingerprint: YY MM DD + 13-byte tester ID */

/* Fixed byte offsets inside OS_SD_NVM (keeps NVM layout explicit and range-checked) */
#define BOOT_NVM_OFF_FINGERPRINT    (0x0000U)
#define BOOT_NVM_OFF_PROG_COUNTER   (0x0020U)    /**< 2-byte big-endian programming counter */
#define BOOT_NVM_OFF_PROG_LIMIT     (0x0024U)    /**< 2-byte big-endian max allowed flashes */

#endif /* BOOT_UDS_CFG_H */
