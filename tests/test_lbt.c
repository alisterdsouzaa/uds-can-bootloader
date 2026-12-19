/**
 * @file test_lbt.c
 * @brief Unit tests for boot/modules/lbt (enable TEST_ENABLE_LBT=1 once implemented).
 */
#include "board_cfg.h"
#include "lbt.h"
#include "mini_test.h"
#include "test_config.h"

#if TEST_ENABLE_LBT
static void test_lbt_lookup_and_bounds(void)
{
    TEST_ASSERT_EQ_U32(lbt_get_block_count(), 1U);
    TEST_ASSERT_EQ_U32(lbt_get_default_app_block(), 0U);

    /* Bootloader address must NOT match any programmable block */
    TEST_ASSERT_EQ_U32(lbt_find_block_by_addr(BOARD_BOOT_START_ADDR), LBT_INVALID_BLOCK_IDX);

    /* App start & last valid byte must match Block 0 */
    TEST_ASSERT_EQ_U32(lbt_find_block_by_addr(BOARD_APP_START_ADDR), 0U);
    TEST_ASSERT_EQ_U32(lbt_find_block_by_addr(BOARD_APP_START_ADDR + BOARD_APP_PARTITION_SIZE - 1U), 0U);
    TEST_ASSERT_EQ_U32(lbt_find_block_by_addr(BOARD_APP_START_ADDR + BOARD_APP_PARTITION_SIZE), LBT_INVALID_BLOCK_IDX);

    /* Range checks including 32-bit unsigned wrap-around attack! */
    TEST_ASSERT(lbt_is_range_in_block(0U, BOARD_APP_START_ADDR, BOARD_APP_PARTITION_SIZE));
    TEST_ASSERT(!lbt_is_range_in_block(0U, BOARD_APP_START_ADDR, 0U));
    TEST_ASSERT(!lbt_is_range_in_block(0U, BOARD_APP_START_ADDR, BOARD_APP_PARTITION_SIZE + 1U));
    TEST_ASSERT(!lbt_is_range_in_block(0U, BOARD_APP_START_ADDR, 0xFFFFFF00UL));
}
#endif

void run_suite_lbt(void)
{
#if TEST_ENABLE_LBT
    RUN_TEST(test_lbt_lookup_and_bounds);
#endif
}
