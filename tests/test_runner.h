#ifndef SHIUN_TEST_RUNNER_H
#define SHIUN_TEST_RUNNER_H

#include <stdio.h>
#include <assert.h>

extern int g_test_pass;
extern int g_test_fail;
extern const char *g_current_test;

#define TEST(name) static void name(void)

#define RUN_TEST(fn)                                           \
    do {                                                       \
        g_current_test = #fn;                                  \
        int before = g_test_fail;                              \
        fn();                                                  \
        if (g_test_fail == before) {                           \
            g_test_pass++;                                     \
            printf("  ok   %s\n", #fn);                        \
        } else {                                               \
            printf("  FAIL %s\n", #fn);                        \
        }                                                      \
    } while (0)

#define EXPECT(cond)                                           \
    do {                                                       \
        if (!(cond)) {                                         \
            g_test_fail++;                                     \
            printf("    expect FAILED at %s:%d : %s\n",        \
                   __FILE__, __LINE__, #cond);                 \
        }                                                      \
    } while (0)

#define EXPECT_EQ(a, b)                                        \
    do {                                                       \
        long la = (long)(a);                                   \
        long lb = (long)(b);                                   \
        if (la != lb) {                                        \
            g_test_fail++;                                     \
            printf("    expect_eq FAILED at %s:%d : "          \
                   "%s=%ld vs %s=%ld\n",                       \
                   __FILE__, __LINE__, #a, la, #b, lb);        \
        }                                                      \
    } while (0)

void register_calibration_tests(void);
void register_adaptive_sampling_tests(void);

#endif
