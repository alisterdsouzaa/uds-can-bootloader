/**
 * @file mini_test.h
 * @brief Minimal zero-dependency C11 unit-test harness for open-uds-boot.
 */
#ifndef TESTS_MINI_TEST_H
#define TESTS_MINI_TEST_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern int g_tests_passed;
extern int g_tests_failed;
extern int g_tests_skipped;
extern bool g_current_test_failed;

#define TEST_ASSERT(cond)                                                                         \
    do {                                                                                          \
        if (!(cond)) {                                                                            \
            printf("    [FAIL] %s:%d: assertion failed: %s\n", __FILE__, __LINE__, #cond);        \
            g_current_test_failed = true;                                                         \
            return;                                                                               \
        }                                                                                         \
    } while (0)

#define TEST_ASSERT_EQ_U32(actual, expected)                                                      \
    do {                                                                                          \
        uint32_t _a = (uint32_t)(actual);                                                         \
        uint32_t _e = (uint32_t)(expected);                                                       \
        if (_a != _e) {                                                                           \
            printf("    [FAIL] %s:%d: %s = 0x%08X (%u), expected 0x%08X (%u)\n",                  \
                   __FILE__, __LINE__, #actual, _a, _a, _e, _e);                                  \
            g_current_test_failed = true;                                                         \
            return;                                                                               \
        }                                                                                         \
    } while (0)

#define TEST_ASSERT_MEM_EQ(actual, expected, len)                                                 \
    do {                                                                                          \
        if (memcmp((actual), (expected), (len)) != 0) {                                           \
            printf("    [FAIL] %s:%d: memory mismatch (%u bytes)\n",                              \
                   __FILE__, __LINE__, (unsigned)(len));                                          \
            g_current_test_failed = true;                                                         \
            return;                                                                               \
        }                                                                                         \
    } while (0)

#define RUN_TEST(fn)                                                                              \
    do {                                                                                          \
        g_current_test_failed = false;                                                            \
        fn();                                                                                     \
        if (g_current_test_failed) {                                                              \
            g_tests_failed++;                                                                     \
        } else {                                                                                  \
            printf("  [PASS] %s\n", #fn);                                                         \
            g_tests_passed++;                                                                     \
        }                                                                                         \
    } while (0)

#define SKIP_TODO_SUITE(name, flag_name)                                                          \
    do {                                                                                          \
        printf("  [TODO] %-28s (enable %s=1 in tests/test_config.h once implemented)\n",          \
               (name), (flag_name));                                                              \
        g_tests_skipped++;                                                                        \
    } while (0)

#endif /* TESTS_MINI_TEST_H */
