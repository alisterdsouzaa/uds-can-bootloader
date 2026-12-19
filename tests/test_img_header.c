/**
 * @file test_img_header.c
 * @brief Unit tests for img_header.h, handover.h, and os/port/host_sim storage physics.
 */
#include "board_cfg.h"
#include "handover.h"
#include "host_sim.h"
#include "img_header.h"
#include "mini_test.h"
#include "test_config.h"

static void build_valid_header(uint8_t raw[IMG_HEADER_SIZE], uint32_t start_addr, uint32_t img_len, uint32_t img_crc)
{
    memset(raw, 0xFF, IMG_HEADER_SIZE);
    memcpy(&raw[0], "20261218T120000", 16U);
    le16_write(&raw[0x10U], 2U);   /* major */
    le16_write(&raw[0x12U], 1U);   /* minor */
    le16_write(&raw[0x14U], 3U);   /* patch */
    le16_write(&raw[0x16U], 0U);   /* variant */
    raw[0x18U] = 1U;               /* release_status */

    le32_write(&raw[0x60U], IMG_HEADER_MAGIC);
    le32_write(&raw[0x64U], start_addr);
    le32_write(&raw[0x68U], img_len);
    le32_write(&raw[0x6CU], img_crc);
    uint32_t hcrc = crc32_calc(&raw[IMG_HEADER_STARTUP_OFFSET], IMG_HEADER_STARTUP_CRC_LEN);
    le32_write(&raw[0x70U], hcrc);
}

static void test_img_header_valid_and_corrupt(void)
{
    uint8_t raw[IMG_HEADER_SIZE];
    img_header_t hdr;
    uint8_t ver_be[IMG_HEADER_VERSION_SIZE];
    const uint8_t expected_ver[IMG_HEADER_VERSION_SIZE] = { 0x00, 0x02, 0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x01 };

    build_valid_header(raw, BOARD_APP_START_ADDR, 0x1000U, 0x12345678UL);
    TEST_ASSERT(img_header_validate_raw(raw, &hdr));
    TEST_ASSERT_EQ_U32(hdr.startup.start_addr, BOARD_APP_START_ADDR);
    TEST_ASSERT_EQ_U32(hdr.startup.image_crc32, 0x12345678UL);

    img_version_to_uds_be(&hdr.version, ver_be);
    TEST_ASSERT_MEM_EQ(ver_be, expected_ver, sizeof(expected_ver));

    /* Single-bit flip in startup block must fail header CRC */
    raw[0x68U] ^= 0x01U;
    TEST_ASSERT(!img_header_validate_raw(raw, NULL));
}

static void test_handover_seal_and_soft_reset(void)
{
    host_sim_reset_all();
    handover_record_t rec, rd;
    handover_clear(&rec);
    rec.cmd = (uint8_t)HANDOVER_CMD_ENTER_PROG_SESSION;
    handover_seal(&rec);

    TEST_ASSERT(handover_is_valid(&rec));
    TEST_ASSERT_EQ_U32((uint32_t)os_storage_write(OS_SD_HANDOVER, 0U, (const uint8_t *)&rec, (uint32_t)sizeof(rec)),
                       (uint32_t)RC_OK);

    /* Software reset must preserve Handover RAM! */
    host_sim_soft_reset();
    TEST_ASSERT_EQ_U32((uint32_t)os_storage_read(OS_SD_HANDOVER, (uint8_t *)&rd, 0U, (uint32_t)sizeof(rd)),
                       (uint32_t)RC_OK);
    TEST_ASSERT(handover_is_valid(&rd));
    TEST_ASSERT_EQ_U32(rd.cmd, (uint32_t)HANDOVER_CMD_ENTER_PROG_SESSION);

    /* Corrupt 1 byte -> CRC rejects */
    rd.cmd ^= 0x01U;
    TEST_ASSERT(!handover_is_valid(&rd));
}

static void test_host_sim_nor_flash_physics(void)
{
    host_sim_reset_all();
    const uint8_t w1[4] = { 0xF0, 0x0F, 0xAA, 0x55 };
    const uint8_t w2[4] = { 0x0F, 0xF0, 0x55, 0xAA };
    uint8_t rd[4] = { 0 };

    /* Unaligned write must be rejected */
    TEST_ASSERT(os_storage_write(OS_SD_FLASH_APP, 2U, w1, 4U) == RC_ERR_ALIGN);

    /* Writing onto erased 0xFF succeeds; second write without erase ANDs bits to 0x00 */
    TEST_ASSERT(os_storage_write(OS_SD_FLASH_APP, 0U, w1, 4U) == RC_OK);
    TEST_ASSERT(os_storage_write(OS_SD_FLASH_APP, 0U, w2, 4U) == RC_OK);
    TEST_ASSERT(os_storage_read(OS_SD_FLASH_APP, rd, 0U, 4U) == RC_OK);
    TEST_ASSERT_EQ_U32(rd[0], 0x00U);
    TEST_ASSERT_EQ_U32(rd[1], 0x00U);

    /* Boot header must be read-only */
    TEST_ASSERT(os_storage_write(OS_SD_BOOT_HEADER, 0U, w1, 4U) == RC_ERR_UNSUPPORTED);
}

void run_suite_img_header(void)
{
    RUN_TEST(test_img_header_valid_and_corrupt);
    RUN_TEST(test_handover_seal_and_soft_reset);
    RUN_TEST(test_host_sim_nor_flash_physics);
}
