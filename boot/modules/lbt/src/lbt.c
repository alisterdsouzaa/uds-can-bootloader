/**
 * @file lbt.c
 * @brief Logical Block Table implementation skeleton — follow boot/modules/lbt/GUIDE.md.
 */
#include "lbt.h"

uint32_t lbt_get_block_count(void)
{
    /* TODO(step 1): Return g_lbt_table.count */
    return 0U;
}

const lbt_block_t *lbt_get_block(uint8_t idx)
{
    /* TODO(step 2): Bounds-check idx < g_lbt_table.count and return &g_lbt_table.blocks[idx] (or NULL). */
    UNUSED(idx);
    return NULL;
}

uint8_t lbt_find_block_by_addr(uint32_t addr)
{
    /* TODO(step 3): Iterate g_lbt_table.blocks and check overflow-safe containment:
     *   (addr >= b->start_addr) && ((addr - b->start_addr) < b->length)
     * Return matching index or LBT_INVALID_BLOCK_IDX. */
    UNUSED(addr);
    return LBT_INVALID_BLOCK_IDX;
}

bool lbt_is_range_in_block(uint8_t idx, uint32_t addr, uint32_t len)
{
    /* TODO(step 4): Fetch block via lbt_get_block(idx). Reject NULL, len == 0, or addr < b->start_addr.
     * Compute offset = addr - b->start_addr and verify:
     *   (offset < b->length) && (len <= (b->length - offset))
     * Never compute (addr + len) directly — it can wrap 32-bit unsigned arithmetic! */
    UNUSED(idx);
    UNUSED(addr);
    UNUSED(len);
    return false;
}

uint8_t lbt_get_default_app_block(void)
{
    /* TODO(step 5): Return index of first block with (flags & LBT_FLAG_STARTUP_DEFAULT) != 0,
     * or LBT_INVALID_BLOCK_IDX if none. */
    return LBT_INVALID_BLOCK_IDX;
}
