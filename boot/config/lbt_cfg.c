/**
 * @file lbt_cfg.c
 * @brief Board-driven Logical Block Table (automatically adapts via boards/<BOARD>/board_cfg.h).
 */
#include "board_cfg.h"
#include "lbt.h"

static const lbt_block_t s_lbt_blocks[] = {
    {
        .block_id   = 0U,
        .flags      = LBT_FLAG_APPLICATION | LBT_FLAG_STARTUP_DEFAULT,
        .start_addr = BOARD_APP_START_ADDR,
        .length     = BOARD_APP_PARTITION_SIZE
    }
};

const lbt_table_t g_lbt_table = {
    .blocks = s_lbt_blocks,
    .count  = (uint32_t)(sizeof(s_lbt_blocks) / sizeof(s_lbt_blocks[0]))
};
