// uses-cert: stamp-file GOLD 9766-3693-E1FA-D62A
/// @file
/// Tests of the sleep timer.
#include <gtest/gtest.h>

#include "sleep_test_constants.hpp"
#include "svc/sleep_timer.hpp"

namespace {

using namespace svc_test;
using svc::SleepAction;
using svc::SleepError;
using svc::SleepStep;
using svc::SleepTimer;

/// The step of a tick with nothing to do.
constexpr SleepStep kNothing{SleepAction::Nothing, 0};

// uses-cert: stamp GOLD 3508-17F2-4B97-2D2A
TEST(SleepTimer, StartsOnlyWithinTheLimits)
{
    SleepTimer timer;
    EXPECT_EQ(timer.start(0, kStartMs).error(), SleepError::OutOfRange);
    EXPECT_EQ(timer.start(kTooManyMinutes, kStartMs).error(),
              SleepError::OutOfRange);
    EXPECT_FALSE(timer.active());
    EXPECT_TRUE(timer.start(1, kStartMs).has_value());
    EXPECT_TRUE(timer.start(kLongestMinutes, kStartMs).has_value());
    EXPECT_TRUE(timer.active());
}

// uses-cert: stamp GOLD 23F9-9A06-4E9D-23A2
TEST(SleepTimer, GoesToStandbyOnceWhenTheTimeIsUp)
{
    SleepTimer timer;
    ASSERT_TRUE(timer.start(2, kStartMs).has_value());
    EXPECT_EQ(timer.tick(kStartMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs),
              (SleepStep{SleepAction::Standby, 0}));
    EXPECT_FALSE(timer.active());
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs + 1), kNothing);
}

// uses-cert: stamp GOLD 83C1-1D31-4A42-4990
TEST(SleepTimer, CountsAcrossTheWrapOfTheClock)
{
    SleepTimer timer;
    ASSERT_TRUE(timer.start(2, kNearWrapMs).has_value());
    EXPECT_EQ(timer.tick(kNearWrapMs + kFadeStartsAtMs - 1), kNothing);
    EXPECT_EQ(timer.tick(kNearWrapMs + kTwoMinutesMs).action,
              SleepAction::Standby);
}

// uses-cert: stamp GOLD 48D0-7B8D-C81A-E42B
TEST(SleepTimer, FadesOutLinearlyAtTheEnd)
{
    SleepTimer timer;
    ASSERT_TRUE(timer.start(2, kStartMs).has_value());
    EXPECT_EQ(timer.tick(kStartMs + kFadeStartsAtMs - 1), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kFadeStartsAtMs),
              (SleepStep{SleepAction::FadeOut, 0}));
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs),
              (SleepStep{SleepAction::FadeOut, kHalfFadeDb}));
    EXPECT_EQ(timer.tick(kStartMs + kLastSleepMs),
              (SleepStep{SleepAction::FadeOut, kLastFadeDb}));
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs).action,
              SleepAction::Standby);
}

// uses-cert: stamp GOLD 1B7E-E6A8-281A-C4D1
TEST(SleepTimer, CancelDuringTheFadeLeavesNothingToDo)
{
    SleepTimer timer;
    ASSERT_TRUE(timer.start(2, kStartMs).has_value());
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs).action,
              SleepAction::FadeOut);
    timer.cancel();
    EXPECT_FALSE(timer.active());
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kNothing);
}

// uses-cert: stamp GOLD B7E3-28F7-BD72-10E5
TEST(SleepTimer, RestartCountsFromTheNewStart)
{
    SleepTimer timer;
    ASSERT_TRUE(timer.start(2, kStartMs).has_value());
    ASSERT_TRUE(timer.start(2, kStartMs + kHalfFadeAtMs).has_value());
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs), kNothing);
    EXPECT_EQ(timer.tick(kStartMs + kHalfFadeAtMs + kTwoMinutesMs).action,
              SleepAction::Standby);
}

// uses-cert: stamp GOLD B64B-AFCA-C37F-161A
TEST(SleepTimer, ARefusedStartKeepsTheRunningSleep)
{
    SleepTimer timer;
    ASSERT_TRUE(timer.start(2, kStartMs).has_value());
    EXPECT_FALSE(timer.start(0, kStartMs + kHalfFadeAtMs).has_value());
    EXPECT_EQ(timer.tick(kStartMs + kTwoMinutesMs).action,
              SleepAction::Standby);
}

}  // namespace
