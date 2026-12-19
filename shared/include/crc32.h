/**
 * @file crc32.h
 * @brief Standard IEEE 802.3 CRC-32 (streaming + one-shot) and CRC-16/CCITT-FALSE.
 */
#ifndef SHARED_CRC32_H
#define SHARED_CRC32_H

#include "platform_types.h"

#define CRC32_INIT_VALUE  (0xFFFFFFFFUL)
#define CRC32_FINAL_XOR   (0xFFFFFFFFUL)

/** Initialize a streaming IEEE 802.3 CRC-32 state. */
uint32_t crc32_init(void);

/** Update streaming CRC-32 with a chunk of bytes (allows verifying large Flash images with small RAM buffers). */
uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len);

/** Finalize streaming CRC-32 (applies final XOR). */
uint32_t crc32_final(uint32_t crc);

/** One-shot IEEE 802.3 CRC-32 over a contiguous buffer (matches Python zlib.crc32). */
uint32_t crc32_calc(const uint8_t *data, size_t len);

/** One-shot CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF, no reflection/final XOR). */
uint16_t crc16_ccitt(const uint8_t *data, size_t len);

#endif /* SHARED_CRC32_H */
