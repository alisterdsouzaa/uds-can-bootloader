/**
 * @file test_config.h
 * @brief Toggle each test suite to 1 as you implement the corresponding module!
 *
 * You can also override from the command line without editing this file:
 *   mingw32-make BOARD=host_sim test TEST_FLAGS=-DTEST_ENABLE_LBT=1
 */
#ifndef TESTS_TEST_CONFIG_H
#define TESTS_TEST_CONFIG_H

/* Implemented out of the box */
#ifndef TEST_ENABLE_SHARED
#define TEST_ENABLE_SHARED          1
#endif

/* Flip each flag to 1 as you complete the module's GUIDE.md! */
#ifndef TEST_ENABLE_LBT
#define TEST_ENABLE_LBT             0
#endif

#ifndef TEST_ENABLE_ISO_TP
#define TEST_ENABLE_ISO_TP          0
#endif

#ifndef TEST_ENABLE_UDS_SERVICES
#define TEST_ENABLE_UDS_SERVICES    0
#endif

#ifndef TEST_ENABLE_FULL_FLASH_FLOW
#define TEST_ENABLE_FULL_FLASH_FLOW 0
#endif

/* Suite entry declarations */
void run_suite_crc32(void);
void run_suite_img_header(void);
void run_suite_lbt(void);
void run_suite_iso_tp(void);
void run_suite_uds_services(void);
void run_suite_full_flash_flow(void);

#endif /* TESTS_TEST_CONFIG_H */
