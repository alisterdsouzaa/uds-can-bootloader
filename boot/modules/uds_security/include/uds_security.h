/**
 * @file uds_security.h
 * @brief UDS Service 0x27 (SecurityAccess) state machine with pluggable seed/key algorithm.
 */
#ifndef BOOT_UDS_SECURITY_H
#define BOOT_UDS_SECURITY_H

#include "uds_cfg.h"
#include "uds_types.h"

typedef enum {
    UDS_SEC_LEVEL_NONE        = 0x00U,
    UDS_SEC_LEVEL_EXTENDED    = 0x01U, /**< Seed 0x01 / Key 0x02 (Extended session) */
    UDS_SEC_LEVEL_PROGRAMMING = 0x11U  /**< Seed 0x11 / Key 0x12 (Programming session) */
} uds_sec_level_t;

typedef enum {
    UDS_SEC_STATE_LOCKED = 0,
    UDS_SEC_STATE_SEED_SENT,
    UDS_SEC_STATE_UNLOCKED,
    UDS_SEC_STATE_LOCKED_DELAY
} uds_sec_state_t;

/** Pluggable cryptographic hooks — swap the demo algorithm for HMAC-SHA256 / CMAC / Ed25519! */
typedef struct {
    void (*generate_seed)(uds_sec_level_t level, uint8_t seed_out[UDS_SEC_SEED_LEN]);
    bool (*verify_key)(uds_sec_level_t level,
                       const uint8_t   seed[UDS_SEC_SEED_LEN],
                       const uint8_t   key[UDS_SEC_KEY_LEN]);
} uds_sec_algo_t;

/** Initialize SecurityAccess FSM (pass NULL to use the built-in educational demo algorithm). */
void uds_security_init(const uds_sec_algo_t *algo);

/** Immediately lock security (called on session change, S3 timeout, or ECU reset). */
void uds_security_lock(void);

/** 1 ms tick: decrements lockout delay timer when in UDS_SEC_STATE_LOCKED_DELAY. */
void uds_security_tick_1ms(void);

/** Handle RequestSeed (sub-functions 0x01 / 0x11). Writes `seed_out` & `*seed_len` on UDS_NRC_OK. */
uds_nrc_t uds_security_request_seed(uds_sec_level_t level, uint8_t *seed_out, uint8_t *seed_len);

/** Handle SendKey (sub-functions 0x02 / 0x12). Validates key length, lockout, sequence, and key. */
uds_nrc_t uds_security_send_key(uds_sec_level_t level, const uint8_t *key, uint8_t key_len);

/** Query helpers used by UDS services to gate protected operations. */
bool            uds_security_is_unlocked(uds_sec_level_t required_level);
uds_sec_state_t uds_security_get_state(void);

/** Built-in educational demo key derivation (DO NOT use in production!). */
void uds_security_demo_compute_key(uds_sec_level_t level,
                                   const uint8_t   seed[UDS_SEC_SEED_LEN],
                                   uint8_t         key_out[UDS_SEC_KEY_LEN]);

#endif /* BOOT_UDS_SECURITY_H */
