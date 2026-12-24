// uses-cert: stamp-file GOLD 19A9-C303-529A-2869
/// @file
/// Tests of the sleep timer.
#include <gtest/gtest.h>

#include "sleep_test_constants.hpp"
#include "svc/sleep_timer.hpp"

namespace {

using namespace svc_test;
using svc::FadeStep;
using svc::SleepMinutes;
using svc::SleepStep;
using svc::SleepTimer;

/// The step of a tick with nothing to do.
const SleepStep kNothing{svc::NoStep{}};

/// The step that asks for standby.
const SleepStep kStandby{svc::EndStep{}};

// uses-cert: stamp GOLD 19EF-A220-96C6-4CE3
TEST(SleepTimer, StartsOnlyWithinTheLimits)
{
    EXPECT_FALSE(SleepMinutes::make(kNoMinutes));
    EXPECT_FALSE(SleepMinutes::make(kTooManyMinutes));
    EXPECT_TRUE(SleepMinutes::make(kLegacyLongestMinutes));
    SleepTimer timer;
    EXPECT_FALSE(timer.active());
    timer.start(kShortestSleep, kStartMs);
    timer.start(kLongestSleep, kStartMs);
    EXPECT_TRUE(timer.active());
}

// uses-cert: stamp GOLD 0E27-936C-4EB8-EE7B
TEST(SleepTimer, EndsOnceWhenTheTimeIsUp)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.tick(kStartMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kStandby);
    EXPECT_FALSE(timer.active());
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs + kOneMs), kNothing);
}

// uses-cert: stamp GOLD 78F2-EBA0-7D31-81F7
TEST(SleepTimer, CountsBeyondThe32BitRangeOfTheClock)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kNearWrapMs);
    EXPECT_EQ(timer.tick(kNearWrapMs + kFadeStartsAtMs - kOneMs), kNothing);
    EXPECT_EQ(timer.tick(kNearWrapMs + kTwoMinutesMs), kStandby);
}

// uses-cert: stamp GOLD 9EFE-BD91-7520-F06B
TEST(SleepTimer, ReportsHowFarTheFadeOutIs)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.tick(kStartMs + kFadeStartsAtMs - kOneMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kFadeStartsAtMs),
              SleepStep{FadeStep{kNoProgress}});
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs),
              SleepStep{FadeStep{kHalfProgress}});
    EXPECT_EQ(timer.tick(kStartMs + kLastSleepMs),
              SleepStep{FadeStep{kLastProgress}});
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kStandby);
}

// uses-cert: stamp GOLD 782C-D6AE-062D-8145
TEST(SleepTimer, AnInstantBeforeTheStartCountsAsTheStart)
{
    SleepTimer timer;
    timer.start(kShortestSleep, kStartMs);
    EXPECT_EQ(timer.tick(kBeforeTheStart), kNothing);
    EXPECT_TRUE(timer.active());
}

// uses-cert: stamp GOLD D0B7-2BA0-9DB9-B481
TEST(SleepTimer, CancelDuringTheFadeLeavesNothingToDo)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_TRUE(std::holds_alternative<FadeStep>(
        timer.tick(kStartMs + kHalfFadeAtMs)));
    timer.cancel();
    EXPECT_FALSE(timer.active());
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kNothing);
}

// uses-cert: stamp GOLD F7FD-66A1-0563-73DD
TEST(SleepTimer, RestartCountsFromTheNewStart)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    timer.start(kTwoMinutes, kStartMs + kHalfFadeAtMs);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + (kHalfFadeAtMs + kTwoMinutesMs)),
              kStandby);
}

// uses-cert: stamp GOLD 5423-D47D-2C1B-6DCF
TEST(SleepTimer, ARefusedStartKeepsTheRunningSleep)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_FALSE(SleepMinutes::make(kNoMinutes));
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kStandby);
}

// uses-cert: stamp GOLD 9561-A358-C295-8259
TEST(SleepTimer, TellsTheTimeLeftNeverBelowZero)
{
    SleepTimer timer;
    EXPECT_FALSE(timer.remaining(kStartMs));
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.remaining(kStartMs), kTwoMinutesMs);
    EXPECT_EQ(timer.remaining(kStartMs + kHalfFadeAtMs), kLeftAtHalfFade);
    EXPECT_EQ(timer.remaining(kStartMs + kTwoMinutesMs), kNothingLeft);
    EXPECT_EQ(timer.remaining(kStartMs + kTwoMinutesMs + kOneMs),
              kNothingLeft);
    EXPECT_EQ(timer.remaining(kBeforeTheStart), kTwoMinutesMs);
    timer.cancel();
    EXPECT_FALSE(timer.remaining(kStartMs));
}

}  // namespace

// The chosen length is told while the sleep runs, and only then.
// uses-cert: stamp GOLD D67C-8EFE-6C22-2519
TEST(SleepTimer, TellsTheChosenLengthWhileItRuns)
{
    SleepTimer timer;
    EXPECT_EQ(timer.chosen(), kNoMinutes);
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.chosen(), kTwoMinutes.value());
    static_cast<void>(timer.tick(kStartMs + kTwoMinutesMs));
    EXPECT_EQ(timer.chosen(), kNoMinutes);
}
