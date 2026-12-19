/**
 * @file test_runner.c
 * @brief Main test runner for PC Host Simulator unit & integration tests.
 */
#include "mini_test.h"
#include "test_config.h"

int  g_tests_passed        = 0;
int  g_tests_failed        = 0;
int  g_tests_skipped       = 0;
bool g_current_test_failed = false;

#if defined(_WIN32)
#define TEST_API __declspec(dllexport)
#else
#define TEST_API
#endif

TEST_API int run_all_tests(void);

TEST_API int run_all_tests(void)
{
    g_tests_passed  = 0;
    g_tests_failed  = 0;
    g_tests_skipped = 0;

    printf("=== open-uds-boot Host Test Suite ===\n");

#if TEST_ENABLE_SHARED
    run_suite_crc32();
    run_suite_img_header();
#endif

#if TEST_ENABLE_LBT
    run_suite_lbt();
#else
    SKIP_TODO_SUITE("lbt", "TEST_ENABLE_LBT");
#endif

#if TEST_ENABLE_ISO_TP
    run_suite_iso_tp();
#else
    SKIP_TODO_SUITE("iso_tp", "TEST_ENABLE_ISO_TP");
#endif

#if TEST_ENABLE_UDS_SERVICES
    run_suite_uds_services();
#else
    SKIP_TODO_SUITE("uds_core + security + svcs", "TEST_ENABLE_UDS_SERVICES");
#endif

#if TEST_ENABLE_FULL_FLASH_FLOW
    run_suite_full_flash_flow();
#else
    SKIP_TODO_SUITE("full_flash_flow + boot_core", "TEST_ENABLE_FULL_FLASH_FLOW");
#endif

    printf("-------------------------------------\n");
    printf("Result: %d passed, %d failed, %d pending TODO suite(s)\n",
           g_tests_passed, g_tests_failed, g_tests_skipped);
    (void)fflush(stdout);

    return (g_tests_failed == 0) ? 0 : 1;
}

int main(void)
{
    return run_all_tests();
}
