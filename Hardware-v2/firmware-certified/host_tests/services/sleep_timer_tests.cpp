// uses-cert: stamp-file GOLD 835B-CBE5-F729-BABB
/// @file
/// Tests of the sleep timer.
#include <gtest/gtest.h>

#include "sleep_test_constants.hpp"
#include "svc/sleep_timer.hpp"

namespace {

using namespace svc_test;
using svc::SleepAction;
using svc::SleepMinutes;
using svc::SleepStep;
using svc::SleepTimer;

/// The step of a tick with nothing to do.
constexpr SleepStep kNothing{SleepAction::Nothing, kNoAttenuation};

// uses-cert: stamp GOLD 6DA7-E3B9-0717-2A14
TEST(SleepTimer, StartsOnlyWithinTheLimits)
{
    EXPECT_FALSE(SleepMinutes::make(kNoMinutes));
    EXPECT_FALSE(SleepMinutes::make(kTooManyMinutes));
    SleepTimer timer;
    EXPECT_FALSE(timer.active());
    timer.start(kShortestSleep, kStartMs);
    timer.start(kLongestSleep, kStartMs);
    EXPECT_TRUE(timer.active());
}

// uses-cert: stamp GOLD 2B22-37D0-8D64-51D9
TEST(SleepTimer, GoesToStandbyOnceWhenTheTimeIsUp)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.tick(kStartMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs),
              (SleepStep{SleepAction::Standby, kNoAttenuation}));
    EXPECT_FALSE(timer.active());
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs + kOneMs), kNothing);
}

// uses-cert: stamp GOLD 30EB-3CF8-7FCB-7F29
TEST(SleepTimer, CountsBeyondThe32BitRangeOfTheClock)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kNearWrapMs);
    EXPECT_EQ(timer.tick(kNearWrapMs + kFadeStartsAtMs - kOneMs), kNothing);
    EXPECT_EQ(timer.tick(kNearWrapMs + kTwoMinutesMs).action,
              SleepAction::Standby);
}

// uses-cert: stamp GOLD B721-ED81-6F3A-4C1E
TEST(SleepTimer, FadesOutLinearlyAtTheEnd)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.tick(kStartMs + kFadeStartsAtMs - kOneMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kFadeStartsAtMs),
              (SleepStep{SleepAction::FadeOut, kNoAttenuation}));
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs),
              (SleepStep{SleepAction::FadeOut, kHalfFadeDb}));
    EXPECT_EQ(timer.tick(kStartMs + kLastSleepMs),
              (SleepStep{SleepAction::FadeOut, kLastFadeDb}));
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs).action,
              SleepAction::Standby);
}

// uses-cert: stamp GOLD 7FF0-7AE4-5A86-B9A9
TEST(SleepTimer, CancelDuringTheFadeLeavesNothingToDo)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs).action,
              SleepAction::FadeOut);
    timer.cancel();
    EXPECT_FALSE(timer.active());
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kNothing);
}

// uses-cert: stamp GOLD 446C-FA70-CBDA-56B1
TEST(SleepTimer, RestartCountsFromTheNewStart)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    timer.start(kTwoMinutes, kStartMs + kHalfFadeAtMs);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + (kHalfFadeAtMs + kTwoMinutesMs)).action,
              SleepAction::Standby);
}

// uses-cert: stamp GOLD 0DAF-B9CD-3139-EEC7
TEST(SleepTimer, ARefusedStartKeepsTheRunningSleep)
{
    SleepTimer timer;
    timer.start(kTwoMinutes, kStartMs);
    EXPECT_FALSE(SleepMinutes::make(kNoMinutes));
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs).action,
              SleepAction::Standby);
}

}  // namespace
