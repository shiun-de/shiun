/*
 * test_calibration.c
 */
#include "test_runner.h"
#include "calibration.h"

#include <stdint.h>

TEST(empty_window_returns_default)
{
    calibration_t c;
    calibration_init(&c);
    EXPECT_EQ(calibration_baseline(&c), 420);
    EXPECT_EQ(calibration_offset(&c), 0);
}

TEST(seven_days_of_bedroom_data)
{
    /* One "floor" reading at 450 ppm per day + peaks at 1500.
     * After 7 days, baseline should be 450, offset = +30. */
    calibration_t c;
    calibration_init(&c);
    uint32_t t = 1000000;     /* arbitrary epoch */
    for (int day = 0; day < 7; day++) {
        calibration_observe(&c, 450, t + 100);    /* the floor */
        calibration_observe(&c, 1500, t + 200);   /* a peak */
        calibration_observe(&c, 800,  t + 300);
        t += 86400;
    }
    EXPECT_EQ(calibration_baseline(&c), 450);
    EXPECT_EQ(calibration_offset(&c), 30);
}

TEST(floor_drifts_upward_offset_grows)
{
    /* Stuffy room: floor climbs 700, 750, 800, 850, 900, 950, 1000 over
     * 7 days. After 7 days the window's min is 700; offset = 280. */
    calibration_t c;
    calibration_init(&c);
    uint32_t t = 0;
    uint16_t floors[7] = { 700, 750, 800, 850, 900, 950, 1000 };
    for (int day = 0; day < 7; day++) {
        calibration_observe(&c, floors[day], t + 100);
        t += 86400;
    }
    EXPECT_EQ(calibration_baseline(&c), 700);
    EXPECT_EQ(calibration_offset(&c), 280);

    /* One more day at 1100 should push the oldest (700) out, baseline=750. */
    calibration_observe(&c, 1100, t + 100);
    EXPECT_EQ(calibration_baseline(&c), 750);
    EXPECT(calibration_offset(&c) > 280);  /* growth confirmed */
}

TEST(reject_garbage_readings)
{
    calibration_t c;
    calibration_init(&c);
    /* 300 ppm and 6000 ppm are out-of-band; they must not move
     * the baseline. */
    calibration_observe(&c, 300,  1000);
    calibration_observe(&c, 6000, 2000);
    EXPECT_EQ(calibration_baseline(&c), 420);
    EXPECT_EQ(calibration_offset(&c), 0);

    /* But a real reading after the garbage does take effect. */
    calibration_observe(&c, 500, 3000);
    EXPECT_EQ(calibration_baseline(&c), 500);
    EXPECT_EQ(calibration_offset(&c), 80);
}

void register_calibration_tests(void)
{
    RUN_TEST(empty_window_returns_default);
    RUN_TEST(seven_days_of_bedroom_data);
    RUN_TEST(floor_drifts_upward_offset_grows);
    RUN_TEST(reject_garbage_readings);
}
