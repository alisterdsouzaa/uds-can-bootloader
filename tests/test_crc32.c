/**
 * @file test_crc32.c
 * @brief Unit tests for shared/src/crc32.c (IEEE 802.3 CRC-32 & CRC-16/CCITT-FALSE).
 */
#include "crc32.h"
#include "mini_test.h"
#include "test_config.h"

static void test_crc32_ieee_check_value(void)
{
    const uint8_t msg[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    TEST_ASSERT_EQ_U32(crc32_calc(msg, sizeof(msg)), 0xCBF43926UL);
}

static void test_crc32_streaming_matches_oneshot(void)
{
    const uint8_t msg[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    uint32_t st = crc32_init();
    st = crc32_update(st, &msg[0], 4U);
    st = crc32_update(st, &msg[4], 5U);
    TEST_ASSERT_EQ_U32(crc32_final(st), crc32_calc(msg, sizeof(msg)));
}

static void test_crc16_ccitt_check_value(void)
{
    const uint8_t msg[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    TEST_ASSERT_EQ_U32(crc16_ccitt(msg, sizeof(msg)), 0x29B1U);
}

void run_suite_crc32(void)
{
    RUN_TEST(test_crc32_ieee_check_value);
    RUN_TEST(test_crc32_streaming_matches_oneshot);
    RUN_TEST(test_crc16_ccitt_check_value);
}
