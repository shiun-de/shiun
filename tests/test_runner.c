/*
 * test_runner.c — tiny harness for Shiun host-side tests.
 */
#include "test_runner.h"

#include <stdio.h>

int g_test_pass = 0;
int g_test_fail = 0;
const char *g_current_test = NULL;

int main(void)
{
    printf("Shiun host tests\n");

    printf(" calibration:\n");
    register_calibration_tests();

    printf(" adaptive_sampling:\n");
    register_adaptive_sampling_tests();

    printf("---\n");
    printf("%d passed, %d failed\n", g_test_pass, g_test_fail);
    return g_test_fail;
}
