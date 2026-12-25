// uses-cert: stamp-file GOLD 024F-5B2F-BFFF-7E5E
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

// uses-cert: stamp GOLD E846-0CD9-A11E-C539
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

// uses-cert: stamp GOLD FF80-0426-43F0-4217
TEST(SleepTimer, EndsOnceWhenTheTimeIsUp)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.tick(kStartMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kStandby);
    EXPECT_FALSE(timer.active());
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs + kOneMs), kNothing);
}

// uses-cert: stamp GOLD A4F2-F6CF-8592-B98F
TEST(SleepTimer, CountsBeyondThe32BitRangeOfTheClock)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kNearWrapMs);
    EXPECT_EQ(timer.tick(kNearWrapMs + kFadeStartsAtMs - kOneMs), kNothing);
    EXPECT_EQ(timer.tick(kNearWrapMs + kTwoMinutesMs), kStandby);
}

// uses-cert: stamp GOLD EB5C-6567-8F67-D074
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

// uses-cert: stamp GOLD A3EA-9369-971C-85BA
TEST(SleepTimer, AnInstantBeforeTheStartCountsAsTheStart)
{
    SleepTimer timer;
    timer.start(kShortestSleep, kStartMs);
    EXPECT_EQ(timer.tick(kBeforeTheStart), kNothing);
    EXPECT_TRUE(timer.active());
}

// uses-cert: stamp GOLD FAB2-596B-DA90-F80F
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

// uses-cert: stamp GOLD C26A-F7C3-EF3F-2AC4
TEST(SleepTimer, RestartCountsFromTheNewStart)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    timer.start(kTwoMinutes, kStartMs + kHalfFadeAtMs);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + (kHalfFadeAtMs + kTwoMinutesMs)),
              kStandby);
}

// uses-cert: stamp GOLD 070C-F03A-74AE-B1E5
TEST(SleepTimer, ARefusedStartKeepsTheRunningSleep)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_FALSE(SleepMinutes::make(kNoMinutes));
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kStandby);
}

// uses-cert: stamp GOLD 9C70-2EC5-BB21-FD25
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
// uses-cert: stamp GOLD 00AA-FB94-0925-3C21
TEST(SleepTimer, TellsTheChosenLengthWhileItRuns)
{
    SleepTimer timer;
    EXPECT_EQ(timer.chosen(), kNoMinutes);
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.chosen(), kTwoMinutes.value());
    static_cast<void>(timer.tick(kStartMs + kTwoMinutesMs));
    EXPECT_EQ(timer.chosen(), kNoMinutes);
}
