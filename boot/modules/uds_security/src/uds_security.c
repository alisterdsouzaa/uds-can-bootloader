/**
 * @file uds_security.c
 * @brief UDS 0x27 SecurityAccess skeleton — follow boot/modules/uds_security/GUIDE.md.
 */
#include "os_api.h"
#include "uds_security.h"

#include <string.h>

typedef struct {
    uds_sec_state_t state;
    uds_sec_level_t active_level;
    uds_sec_level_t pending_level;
    uint8_t         seed[UDS_SEC_SEED_LEN];
    uint8_t         failed_attempts;
    uint32_t        delay_timer_ms;
    uds_sec_algo_t  algo;
} uds_sec_ctx_t;

static uds_sec_ctx_t s_sec;

/* Educational demo seed/key callbacks (replaceable via uds_security_init) */
static void demo_generate_seed(uds_sec_level_t level, uint8_t seed_out[UDS_SEC_SEED_LEN])
{
    uint32_t t = os_sys_get_tick_ms() ^ 0x5A3C9611UL ^ ((uint32_t)level << 16U);
    for (uint8_t i = 0U; i < UDS_SEC_SEED_LEN; ++i) {
        t = (t * 1664525UL) + 1013904223UL;
        seed_out[i] = (uint8_t)((t >> 24U) & 0xFFU);
    }
    /* Ensure seed is never all-zero (all-zero seed means "already unlocked" in ISO 14229-1!) */
    seed_out[0] |= 0x01U;
}

void uds_security_demo_compute_key(uds_sec_level_t level,
                                   const uint8_t   seed[UDS_SEC_SEED_LEN],
                                   uint8_t         key_out[UDS_SEC_KEY_LEN])
{
    /* Simple deterministic demo transform for learning/unit-testing (NEVER use in production). */
    for (uint8_t i = 0U; i < UDS_SEC_KEY_LEN; ++i) {
        key_out[i] = (uint8_t)((seed[i] ^ (uint8_t)(0xA5U + (uint8_t)level)) + (uint8_t)(i * 7U));
    }
}

static bool demo_verify_key(uds_sec_level_t level,
                            const uint8_t   seed[UDS_SEC_SEED_LEN],
                            const uint8_t   key[UDS_SEC_KEY_LEN])
{
    uint8_t expected[UDS_SEC_KEY_LEN];
    uds_security_demo_compute_key(level, seed, expected);

    /* Constant-time comparison avoids timing side-channels */
    uint8_t diff = 0U;
    for (uint8_t i = 0U; i < UDS_SEC_KEY_LEN; ++i) {
        diff |= (uint8_t)(expected[i] ^ key[i]);
    }
    return (diff == 0U);
}

void uds_security_init(const uds_sec_algo_t *algo)
{
    memset(&s_sec, 0, sizeof(s_sec));
    s_sec.state = UDS_SEC_STATE_LOCKED;

    if ((algo != NULL) && (algo->generate_seed != NULL) && (algo->verify_key != NULL)) {
        s_sec.algo = *algo;
    } else {
        s_sec.algo.generate_seed = demo_generate_seed;
        s_sec.algo.verify_key    = demo_verify_key;
    }
}

void uds_security_lock(void)
{
    /* TODO(step 1): Reset active_level & pending_level to UDS_SEC_LEVEL_NONE, zero s_sec.seed.
     * Note: If currently in UDS_SEC_STATE_LOCKED_DELAY, keep the lockout delay running! */
}

void uds_security_tick_1ms(void)
{
    /* TODO(step 2): If state == UDS_SEC_STATE_LOCKED_DELAY:
     *   decrement delay_timer_ms; when it reaches 0 -> state = UDS_SEC_STATE_LOCKED, failed_attempts = 0. */
}

uds_nrc_t uds_security_request_seed(uds_sec_level_t level, uint8_t *seed_out, uint8_t *seed_len)
{
    /* TODO(step 3):
     *   1. Reject NULL pointers -> UDS_NRC_GENERAL_REJECT.
     *   2. If state == UDS_SEC_STATE_LOCKED_DELAY -> return UDS_NRC_TIME_DELAY_NOT_EXPIRED (0x37).
     *   3. If state == UDS_SEC_STATE_UNLOCKED && active_level == level ->
     *      ISO 14229-1: return all-zero seed of length UDS_SEC_SEED_LEN and UDS_NRC_OK!
     *   4. Otherwise call s_sec.algo.generate_seed(level, s_sec.seed), copy to seed_out,
     *      set *seed_len = UDS_SEC_SEED_LEN, pending_level = level, state = UDS_SEC_STATE_SEED_SENT. */
    UNUSED(level);
    UNUSED(seed_out);
    UNUSED(seed_len);
    return UDS_NRC_CONDITIONS_NOT_CORRECT;
}

uds_nrc_t uds_security_send_key(uds_sec_level_t level, const uint8_t *key, uint8_t key_len)
{
    /* TODO(step 4) — STRICT ISO 14229-1 NRC PRECEDENCE ORDER:
     *   1. If key_len != UDS_SEC_KEY_LEN -> UDS_NRC_INCORRECT_MSG_LEN (0x13)  [CHECK LENGTH FIRST!]
     *   2. If state == UDS_SEC_STATE_LOCKED_DELAY -> UDS_NRC_TIME_DELAY_NOT_EXPIRED (0x37)
     *   3. If state != UDS_SEC_STATE_SEED_SENT || pending_level != level -> UDS_NRC_REQUEST_SEQUENCE_ERROR (0x24)
     *   4. Call s_sec.algo.verify_key(level, s_sec.seed, key):
     *        - Valid   -> state = UNLOCKED, active_level = level, failed_attempts = 0, zero seed, return UDS_NRC_OK.
     *        - Invalid -> increment failed_attempts, zero seed:
     *            * If failed_attempts >= UDS_SEC_MAX_ATTEMPTS ->
     *              state = LOCKED_DELAY, delay_timer_ms = UDS_SEC_LOCKOUT_DELAY_MS,
     *              return UDS_NRC_EXCEEDED_NUM_ATTEMPTS (0x36).
     *            * Else -> state = LOCKED, return UDS_NRC_INVALID_KEY (0x35). */
    UNUSED(level);
    UNUSED(key);
    UNUSED(key_len);
    return UDS_NRC_CONDITIONS_NOT_CORRECT;
}

bool uds_security_is_unlocked(uds_sec_level_t required_level)
{
    return (s_sec.state == UDS_SEC_STATE_UNLOCKED) && (s_sec.active_level == required_level);
}

uds_sec_state_t uds_security_get_state(void)
{
    return s_sec.state;
}
