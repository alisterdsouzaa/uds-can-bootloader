/**
 * @file crc32.c
 * @brief Pure C11 IEEE 802.3 CRC-32 (matches Python zlib.crc32) and CRC-16/CCITT-FALSE.
 */
#include "crc32.h"

#define CRC32_POLY_REFLECTED (0xEDB88320UL)
#define CRC16_POLY_CCITT     (0x1021U)

uint32_t crc32_init(void)
{
    return CRC32_INIT_VALUE;
}

uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len)
{
    if (data == NULL) {
        return crc;
    }

    for (size_t i = 0U; i < len; ++i) {
        crc ^= (uint32_t)data[i];
        for (uint8_t bit = 0U; bit < 8U; ++bit) {
            if ((crc & 1UL) != 0UL) {
                crc = (crc >> 1U) ^ CRC32_POLY_REFLECTED;
            } else {
                crc >>= 1U;
            }
        }
    }

    return crc;
}

uint32_t crc32_final(uint32_t crc)
{
    return crc ^ CRC32_FINAL_XOR;
}

uint32_t crc32_calc(const uint8_t *data, size_t len)
{
    return crc32_final(crc32_update(crc32_init(), data, len));
}

uint16_t crc16_ccitt(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFU;

    if (data == NULL) {
        return crc;
    }

    for (size_t i = 0U; i < len; ++i) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8U);
        for (uint8_t bit = 0U; bit < 8U; ++bit) {
            if ((crc & 0x8000U) != 0U) {
                crc = (uint16_t)((uint16_t)(crc << 1U) ^ CRC16_POLY_CCITT);
            } else {
                crc = (uint16_t)(crc << 1U);
            }
        }
    }

    return crc;
}
