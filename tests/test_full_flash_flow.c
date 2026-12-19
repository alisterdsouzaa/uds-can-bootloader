/**
 * @file test_full_flash_flow.c
 * @brief End-to-end simulated UDS Flash download & boot_core validation test
 *        (enable TEST_ENABLE_FULL_FLASH_FLOW=1 once uds_transfer & boot_core are implemented).
 */
#include "board_cfg.h"
#include "boot_core.h"
#include "crc32.h"
#include "host_sim.h"
#include "img_header.h"
#include "mini_test.h"
#include "test_config.h"
#include "uds_transfer.h"

#if TEST_ENABLE_FULL_FLASH_FLOW
static void test_end_to_end_download_and_boot_validate(void)
{
    host_sim_reset_all();
    uds_transfer_init();

    /* Build a minimal 512-byte fake Cortex-M app image with plausible vector table */
    static uint8_t s_fake_img[BOARD_APP_PARTITION_SIZE];
    memset(s_fake_img, 0xFF, sizeof(s_fake_img));
    le32_write(&s_fake_img[0], BOARD_RAM_START_ADDR + BOARD_RAM_SIZE - 0x100U); /* MSP */
    le32_write(&s_fake_img[4], BOARD_APP_START_ADDR + 0x41U);                   /* Thumb Reset_Handler */

    /* Populate signed img_header_t at last 128 bytes */
    uint32_t hdr_off = BOARD_APP_PARTITION_SIZE - IMG_HEADER_SIZE;
    uint32_t img_len = hdr_off + IMG_HEADER_STARTUP_OFFSET;
    memcpy(&s_fake_img[hdr_off], "20261218T123456", 16U);
    le16_write(&s_fake_img[hdr_off + 0x10U], 1U);
    uint32_t img_crc = crc32_calc(s_fake_img, img_len);
    le32_write(&s_fake_img[hdr_off + 0x60U], IMG_HEADER_MAGIC);
    le32_write(&s_fake_img[hdr_off + 0x64U], BOARD_APP_START_ADDR);
    le32_write(&s_fake_img[hdr_off + 0x68U], img_len);
    le32_write(&s_fake_img[hdr_off + 0x6CU], img_crc);
    uint32_t hcrc = crc32_calc(&s_fake_img[hdr_off + IMG_HEADER_STARTUP_OFFSET], IMG_HEADER_STARTUP_CRC_LEN);
    le32_write(&s_fake_img[hdr_off + 0x70U], hcrc);

    /* Erase -> RequestDownload -> TransferData loop (exercises BSC 0xFF -> 0x00 wrap!) -> Exit */
    TEST_ASSERT_EQ_U32((uint32_t)uds_transfer_erase_memory(BOARD_APP_START_ADDR, BOARD_APP_PARTITION_SIZE),
                       (uint32_t)UDS_NRC_OK);

    uint16_t max_blk = 0U;
    TEST_ASSERT_EQ_U32((uint32_t)uds_transfer_request_download(0x00U, 0x44U, BOARD_APP_START_ADDR,
                                                               BOARD_APP_PARTITION_SIZE, &max_blk),
                       (uint32_t)UDS_NRC_OK);

    uint8_t  bsc = 1U;
    uint32_t pos = 0U;
    while (pos < BOARD_APP_PARTITION_SIZE) {
        uint16_t chunk = (uint16_t)((BOARD_APP_PARTITION_SIZE - pos > 1024U) ? 1024U : (BOARD_APP_PARTITION_SIZE - pos));
        TEST_ASSERT_EQ_U32((uint32_t)uds_transfer_data(bsc, &s_fake_img[pos], chunk), (uint32_t)UDS_NRC_OK);
        pos += chunk;
        bsc = (uint8_t)(bsc + 1U);
    }

    TEST_ASSERT_EQ_U32((uint32_t)uds_transfer_exit(), (uint32_t)UDS_NRC_OK);

    /* Verify CheckMemory + CheckDependencies + boot_core_validate_app() */
    bool valid = false;
    TEST_ASSERT_EQ_U32((uint32_t)uds_transfer_check_memory(BOARD_APP_START_ADDR, img_len, img_crc, &valid),
                       (uint32_t)UDS_NRC_OK);
    TEST_ASSERT(valid);

    valid = false;
    TEST_ASSERT_EQ_U32((uint32_t)uds_transfer_check_dependencies(&valid), (uint32_t)UDS_NRC_OK);
    TEST_ASSERT(valid);

    uint32_t entry = 0U;
    TEST_ASSERT(boot_core_validate_app(&entry));
    TEST_ASSERT_EQ_U32(entry, BOARD_APP_START_ADDR);
}
#endif

void run_suite_full_flash_flow(void)
{
#if TEST_ENABLE_FULL_FLASH_FLOW
    RUN_TEST(test_end_to_end_download_and_boot_validate);
#endif
}
