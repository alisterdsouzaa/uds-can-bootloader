/**
 * @file platform_types.h
 * @brief Common C11 types, return codes, and explicit endian helpers shared across all layers.
 *
 * Pure standard C11 — zero MCU or vendor dependencies.
 */
#ifndef SHARED_PLATFORM_TYPES_H
#define SHARED_PLATFORM_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UNUSED(x) ((void)(x))

#if defined(__GNUC__) || defined(__clang__)
#define PACKED __attribute__((packed))
#else
#define PACKED
#endif

/** Unified return status codes used across shared/, os/, boot/, and app/. */
typedef enum {
    RC_OK              = 0,
    RC_ERR             = -1,
    RC_ERR_NULL        = -2,
    RC_ERR_RANGE       = -3,
    RC_ERR_ALIGN       = -4,
    RC_ERR_BUSY        = -5,
    RC_ERR_TIMEOUT     = -6,
    RC_ERR_CRC         = -7,
    RC_ERR_UNSUPPORTED = -8,
    RC_ERR_STATE       = -9
} rc_t;

/* Explicit endian serialization helpers (safe on both Little- and Big-Endian MCUs). */

static inline uint16_t be16_read(const uint8_t *buf)
{
    return (uint16_t)(((uint16_t)buf[0] << 8U) | (uint16_t)buf[1]);
}

static inline void be16_write(uint8_t *buf, uint16_t val)
{
    buf[0] = (uint8_t)((val >> 8U) & 0xFFU);
    buf[1] = (uint8_t)(val & 0xFFU);
}

static inline uint32_t be32_read(const uint8_t *buf)
{
    return ((uint32_t)buf[0] << 24U) |
           ((uint32_t)buf[1] << 16U) |
           ((uint32_t)buf[2] << 8U)  |
           (uint32_t)buf[3];
}

static inline void be32_write(uint8_t *buf, uint32_t val)
{
    buf[0] = (uint8_t)((val >> 24U) & 0xFFU);
    buf[1] = (uint8_t)((val >> 16U) & 0xFFU);
    buf[2] = (uint8_t)((val >> 8U) & 0xFFU);
    buf[3] = (uint8_t)(val & 0xFFU);
}

static inline uint16_t le16_read(const uint8_t *buf)
{
    return (uint16_t)(((uint16_t)buf[1] << 8U) | (uint16_t)buf[0]);
}

static inline void le16_write(uint8_t *buf, uint16_t val)
{
    buf[0] = (uint8_t)(val & 0xFFU);
    buf[1] = (uint8_t)((val >> 8U) & 0xFFU);
}

static inline uint32_t le32_read(const uint8_t *buf)
{
    return ((uint32_t)buf[3] << 24U) |
           ((uint32_t)buf[2] << 16U) |
           ((uint32_t)buf[1] << 8U)  |
           (uint32_t)buf[0];
}

static inline void le32_write(uint8_t *buf, uint32_t val)
{
    buf[0] = (uint8_t)(val & 0xFFU);
    buf[1] = (uint8_t)((val >> 8U) & 0xFFU);
    buf[2] = (uint8_t)((val >> 16U) & 0xFFU);
    buf[3] = (uint8_t)((val >> 24U) & 0xFFU);
}

#endif /* SHARED_PLATFORM_TYPES_H */
