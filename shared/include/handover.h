/**
 * @file handover.h
 * @brief Shared no-init RAM mailbox contract between Bootloader and Application.
 *
 * Placed in a NOLOAD RAM region (e.g., top 256 B of SRAM) that startup code
 * does NOT clear during reset. Protected by a magic word and CRC-16/CCITT-FALSE
 * so random SRAM power-on garbage is safely rejected.
 */
#ifndef SHARED_HANDOVER_H
#define SHARED_HANDOVER_H

#include "crc32.h"
#include "platform_types.h"

#define HANDOVER_MAGIC       (0x484F5652UL) /* "HOVR" */
#define HANDOVER_VERSION     (1U)
#define HANDOVER_MAX_PAYLOAD (8U)

typedef enum {
    HANDOVER_CMD_NONE                     = 0x00U,
    HANDOVER_CMD_STAY_IN_BOOT             = 0x01U, /**< Stay in bootloader UDS mode */
    HANDOVER_CMD_ENTER_PROG_SESSION       = 0x02U, /**< App -> Boot: enter Programming session + send 0x50 02 */
    HANDOVER_CMD_DEFERRED_DEFAULT_SESSION = 0x03U, /**< Boot -> Boot: send 0x50 01 after reset */
    HANDOVER_CMD_DEFERRED_ECU_RESET       = 0x04U  /**< Boot -> Boot: send 0x51 01 after reset */
} handover_cmd_t;

typedef struct PACKED {
    uint32_t magic;
    uint8_t  version;
    uint8_t  cmd;
    uint8_t  payload_len;
    uint8_t  reserved;
    uint8_t  payload[HANDOVER_MAX_PAYLOAD];
    uint16_t crc16;
} handover_record_t;

_Static_assert(sizeof(handover_record_t) == 18U, "handover_record_t size must stay 18 bytes");

/** Populate magic, version, and CRC-16 so the record is valid across reset. */
static inline void handover_seal(handover_record_t *rec)
{
    if (rec == NULL) {
        return;
    }
    rec->magic    = HANDOVER_MAGIC;
    rec->version  = HANDOVER_VERSION;
    rec->reserved = 0U;
    rec->crc16    = crc16_ccitt((const uint8_t *)rec, offsetof(handover_record_t, crc16));
}

/** Check magic, version, and CRC-16; returns false on cold power-on garbage. */
static inline bool handover_is_valid(const handover_record_t *rec)
{
    if (rec == NULL) {
        return false;
    }
    if ((rec->magic != HANDOVER_MAGIC) || (rec->version != HANDOVER_VERSION)) {
        return false;
    }
    if (rec->payload_len > HANDOVER_MAX_PAYLOAD) {
        return false;
    }
    uint16_t expected = crc16_ccitt((const uint8_t *)rec, offsetof(handover_record_t, crc16));
    return (expected == rec->crc16);
}

/** Zero and invalidate a handover record. */
static inline void handover_clear(handover_record_t *rec)
{
    if (rec == NULL) {
        return;
    }
    uint8_t *p = (uint8_t *)rec;
    for (size_t i = 0U; i < sizeof(handover_record_t); ++i) {
        p[i] = 0U;
    }
}

#endif /* SHARED_HANDOVER_H */
