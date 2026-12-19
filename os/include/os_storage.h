/**
 * @file os_storage.h
 * @brief Unified handle-based storage interface for Flash, Headers, NVM/EEPROM, and Handover RAM.
 *
 * By routing ALL non-volatile, Flash, header, and handover accesses through this interface,
 * boot/ stays 100% portable across STM32, TI MCUs, external Flash, and PC host_sim.
 */
#ifndef OS_STORAGE_H
#define OS_STORAGE_H

#include "platform_types.h"

typedef enum {
    OS_SD_FLASH_APP = 0U,   /**< Application Flash partition (offset 0 = BOARD_APP_START_ADDR) */
    OS_SD_BOOT_HEADER,      /**< 128-byte Bootloader img_header_t slot (read-only) */
    OS_SD_APP_HEADER,       /**< 128-byte Application img_header_t slot */
    OS_SD_NVM,              /**< Non-volatile memory / EEPROM (fingerprints, counters, DIDs) */
    OS_SD_HANDOVER,         /**< Shared NOLOAD handover RAM mailbox surviving reset */
    OS_SD_COUNT
} os_storage_dev_t;

typedef struct {
    uint32_t base_addr;         /**< Physical/logical start address (for LBT / UDS address mapping) */
    uint32_t size;              /**< Total byte capacity of this storage device */
    uint32_t write_align_bytes; /**< Required minimum write granularity (1, 4, 8, 16) */
    uint8_t  erased_byte;       /**< Byte value after erase (typically 0xFF) */
} os_storage_info_t;

/** Query geometry/capabilities of a storage device. */
rc_t os_storage_get_info(os_storage_dev_t dev, os_storage_info_t *info);

/** Read `len` bytes starting at `offset` relative to the start of `dev`. */
rc_t os_storage_read(os_storage_dev_t dev, uint8_t *dst, uint32_t offset, uint32_t len);

/** Write `len` bytes starting at `offset` relative to the start of `dev`. */
rc_t os_storage_write(os_storage_dev_t dev, uint32_t offset, const uint8_t *src, uint32_t len);

/** Erase all physical sectors/pages overlapping `[offset, offset + len)` on `dev`. */
rc_t os_storage_erase(os_storage_dev_t dev, uint32_t offset, uint32_t len);

#endif /* OS_STORAGE_H */
