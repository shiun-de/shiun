/*
 * test_adaptive_sampling.c
 */
#include "test_runner.h"
#include "adaptive_sampling.h"

#include <stdint.h>

TEST(flat_input_stays_stable)
{
    adaptive_sampler_t a;
    adaptive_init(&a);
    uint32_t t = 0;
    /* Eight samples at stable cadence, no change. */
    for (int i = 0; i < 8; i++) {
        sampling_tier_t tier = adaptive_observe(&a, 500, t);
        EXPECT_EQ(tier, TIER_STABLE);
        t += SAMPLING_INTERVAL_STABLE_S;
    }
    EXPECT_EQ(adaptive_next_interval_s(&a), SAMPLING_INTERVAL_STABLE_S);
}

TEST(linear_rise_escalates_to_drifting)
{
    adaptive_sampler_t a;
    adaptive_init(&a);
    /* Seed prior. */
    adaptive_observe(&a, 500, 0);
    /* 50 ppm rise across the stable cadence (600 s)
     * -> 50 ppm / 10 min = 5 ppm/min. That's still STABLE.
     * So push harder: 50 ppm rise in 30 s -> 100 ppm/min -> RAPID line.
     * Use a moderate gradient that lands in DRIFTING: 50 ppm in 60 s
     * = 50 ppm/min, which is between 20 and 100. */
    sampling_tier_t tier = adaptive_observe(&a, 550, 60);
    EXPECT_EQ(tier, TIER_DRIFTING);
}

TEST(steep_rise_to_rapid)
{
    adaptive_sampler_t a;
    adaptive_init(&a);
    adaptive_observe(&a, 500, 0);
    /* 300 ppm rise in 30 s = 600 ppm/min ≫ 100 → RAPID. */
    sampling_tier_t tier = adaptive_observe(&a, 800, 30);
    EXPECT_EQ(tier, TIER_RAPID);
    EXPECT_EQ(adaptive_next_interval_s(&a), SAMPLING_INTERVAL_RAPID_S);
}

TEST(relax_requires_two_consecutive_lower)
{
    adaptive_sampler_t a;
    adaptive_init(&a);
    /* Climb fast to RAPID. */
    adaptive_observe(&a, 500, 0);
    sampling_tier_t tier = adaptive_observe(&a, 1500, 30);
    EXPECT_EQ(tier, TIER_RAPID);

    /* One quiet reading: slope ~0 → would classify STABLE — but
     * hysteresis must hold us at RAPID. */
    tier = adaptive_observe(&a, 1500, 60);
    EXPECT_EQ(tier, TIER_RAPID);

    /* Second quiet reading → transition allowed, drops to STABLE. */
    tier = adaptive_observe(&a, 1500, 90);
    EXPECT_EQ(tier, TIER_STABLE);
}

TEST(night_mode_holds_stable_until_breach)
{
    adaptive_sampler_t a;
    adaptive_init(&a);
    adaptive_set_night_mode(&a, 1);

    /* A rapid rise to 1500 ppm under night mode: still STABLE because
     * we haven't crossed the 2000 ppm breach. */
    adaptive_observe(&a, 500, 0);
    sampling_tier_t tier = adaptive_observe(&a, 1500, 30);
    EXPECT_EQ(tier, TIER_STABLE);

    /* Cross 2000 ppm: night mode no longer suppresses the slope. */
    tier = adaptive_observe(&a, 2100, 60);
    EXPECT(tier != TIER_STABLE);
}

void register_adaptive_sampling_tests(void)
{
    RUN_TEST(flat_input_stays_stable);
    RUN_TEST(linear_rise_escalates_to_drifting);
    RUN_TEST(steep_rise_to_rapid);
    RUN_TEST(relax_requires_two_consecutive_lower);
    RUN_TEST(night_mode_holds_stable_until_breach);
}
