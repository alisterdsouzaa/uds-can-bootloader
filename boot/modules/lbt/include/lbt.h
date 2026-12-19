/**
 * @file lbt.h
 * @brief Logical Block Table (LBT) — defines valid Flash partitions for Erase/Download/Boot.
 */
#ifndef BOOT_LBT_H
#define BOOT_LBT_H

#include "platform_types.h"

#define LBT_INVALID_BLOCK_IDX    (0xFFU)

#define LBT_FLAG_APPLICATION     (1U << 0U) /**< Executable application block */
#define LBT_FLAG_DATA            (1U << 1U) /**< Calibration / non-executable data block */
#define LBT_FLAG_STARTUP_DEFAULT (1U << 2U) /**< Default application block to boot */

typedef struct {
    uint8_t  block_id;
    uint8_t  flags;
    uint32_t start_addr;
    uint32_t length;
} lbt_block_t;

typedef struct {
    const lbt_block_t *blocks;
    uint32_t           count;
} lbt_table_t;

/** Board-configured LBT defined in boot/config/lbt_cfg.c. */
extern const lbt_table_t g_lbt_table;

/** Return total number of configured logical blocks. */
uint32_t lbt_get_block_count(void);

/** Return pointer to block `idx`, or NULL if out of range. */
const lbt_block_t *lbt_get_block(uint8_t idx);

/** Find block index containing `addr`, or LBT_INVALID_BLOCK_IDX if none matches. */
uint8_t lbt_find_block_by_addr(uint32_t addr);

/**
 * Overflow-safe containment check: returns true iff `len > 0` and
 * `[addr, addr + len)` lies completely inside logical block `idx`.
 */
bool lbt_is_range_in_block(uint8_t idx, uint32_t addr, uint32_t len);

/** Find the default startup application block index, or LBT_INVALID_BLOCK_IDX. */
uint8_t lbt_get_default_app_block(void);

#endif /* BOOT_LBT_H */
