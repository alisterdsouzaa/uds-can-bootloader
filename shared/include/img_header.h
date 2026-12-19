/**
 * @file img_header.h
 * @brief 128-byte partition header contract shared by Bootloader, Application, and tools/img_sign.py.
 *
 * Binary layout (all multi-byte integers stored Little-Endian in Flash):
 *   0x00..0x0F (16 B) : build_time[16]  ("YYYYMMDDTHHMMSS\0")
 *   0x10..0x18 ( 9 B) : version         (major, minor, patch, variant: u16 each; release_status: u8)
 *   0x19..0x5F (71 B) : reserved        (0xFF)
 *   0x60..0x73 (20 B) : startup         (magic, start_addr, image_len, image_crc32, header_crc32)
 *   0x74..0x7F (12 B) : pad             (0xFF)
 */
#ifndef SHARED_IMG_HEADER_H
#define SHARED_IMG_HEADER_H

#include "crc32.h"
#include "platform_types.h"

#define IMG_HEADER_SIZE            (128U)
#define IMG_HEADER_BUILD_TIME_SIZE (16U)
#define IMG_HEADER_VERSION_SIZE    (9U)
#define IMG_HEADER_RESERVED_SIZE   (71U)
#define IMG_HEADER_STARTUP_OFFSET  (0x60U)
#define IMG_HEADER_STARTUP_CRC_LEN (16U) /* magic + start_addr + image_len + image_crc32 */
#define IMG_HEADER_PAD_SIZE        (12U)

#define IMG_HEADER_MAGIC           (0xA5C3E10FUL)

typedef struct PACKED {
    uint16_t major;
    uint16_t minor;
    uint16_t patch;
    uint16_t variant;
    uint8_t  release_status;
} img_version_t;

typedef struct PACKED {
    uint32_t magic;
    uint32_t start_addr;
    uint32_t image_len;
    uint32_t image_crc32;
    uint32_t header_crc32;
} img_startup_t;

typedef struct PACKED {
    char          build_time[IMG_HEADER_BUILD_TIME_SIZE];
    img_version_t version;
    uint8_t       reserved[IMG_HEADER_RESERVED_SIZE];
    img_startup_t startup;
    uint8_t       pad[IMG_HEADER_PAD_SIZE];
} img_header_t;

_Static_assert(sizeof(img_version_t) == IMG_HEADER_VERSION_SIZE, "img_version_t must be 9 bytes");
_Static_assert(sizeof(img_header_t) == IMG_HEADER_SIZE, "img_header_t must be 128 bytes");
_Static_assert(offsetof(img_header_t, startup) == IMG_HEADER_STARTUP_OFFSET, "startup must begin at 0x60");

/** Decode raw 128-byte Flash slot into an endian-safe img_header_t (works on LE and BE targets). */
static inline void img_header_decode(const uint8_t raw[IMG_HEADER_SIZE], img_header_t *out)
{
    for (size_t i = 0U; i < IMG_HEADER_BUILD_TIME_SIZE; ++i) {
        out->build_time[i] = (char)raw[i];
    }
    out->version.major          = le16_read(&raw[0x10U]);
    out->version.minor          = le16_read(&raw[0x12U]);
    out->version.patch          = le16_read(&raw[0x14U]);
    out->version.variant        = le16_read(&raw[0x16U]);
    out->version.release_status = raw[0x18U];

    for (size_t i = 0U; i < IMG_HEADER_RESERVED_SIZE; ++i) {
        out->reserved[i] = raw[0x19U + i];
    }

    out->startup.magic        = le32_read(&raw[0x60U]);
    out->startup.start_addr   = le32_read(&raw[0x64U]);
    out->startup.image_len    = le32_read(&raw[0x68U]);
    out->startup.image_crc32  = le32_read(&raw[0x6CU]);
    out->startup.header_crc32 = le32_read(&raw[0x70U]);

    for (size_t i = 0U; i < IMG_HEADER_PAD_SIZE; ++i) {
        out->pad[i] = raw[0x74U + i];
    }
}

/** Validate magic word and header_crc32 over raw 128-byte header bytes. */
static inline bool img_header_validate_raw(const uint8_t raw[IMG_HEADER_SIZE], img_header_t *out)
{
    img_header_t hdr;
    img_header_decode(raw, &hdr);

    if (hdr.startup.magic != IMG_HEADER_MAGIC) {
        return false;
    }

    uint32_t expected_crc = crc32_calc(&raw[IMG_HEADER_STARTUP_OFFSET], IMG_HEADER_STARTUP_CRC_LEN);
    if (expected_crc != hdr.startup.header_crc32) {
        return false;
    }

    if (out != NULL) {
        *out = hdr;
    }
    return true;
}

/** Serialize version to 9-byte big-endian UDS DID format (0xF109, 0xF10A, 0xF189). */
static inline void img_version_to_uds_be(const img_version_t *ver, uint8_t dst[IMG_HEADER_VERSION_SIZE])
{
    be16_write(&dst[0], ver->major);
    be16_write(&dst[2], ver->minor);
    be16_write(&dst[4], ver->patch);
    be16_write(&dst[6], ver->variant);
    dst[8] = ver->release_status;
}

#endif /* SHARED_IMG_HEADER_H */
