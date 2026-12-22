// uses-cert: stamp-file GOLD 4B30-F488-6596-ED20
/// @file
/// Tests of the clock that keeps one sample and extrapolates from it.
#include <gtest/gtest.h>

#include <thread>

#include "clock_test_values.hpp"
#include "local_time_values.hpp"
#include "svc/clock.hpp"

namespace {

using namespace svc_test;
using svc::ClockError;
using svc::ClockState;
using svc::TimeSource;

/// A clock that got a network sample at the instant of the tests.
// uses-cert: stamp GOLD 5FCD-9609-8BB8-FD41
void give(svc::Clock& clock)
{
    ASSERT_TRUE(clock.offer(sampleOf(TimeSource::Network, kTakenAtMs)));
}

// uses-cert: stamp GOLD 0999-1B0B-0CF2-64FA
TEST(Clock, GivesNoTimeBeforeTheFirstSample)
{
    const svc::Clock clock;
    const auto now = clock.now(atMs(kTakenAtMs));
    ASSERT_FALSE(now.has_value());
    EXPECT_EQ(now.error(), ClockError::NotSynced);
    EXPECT_FALSE(clock.utc(atMs(kTakenAtMs)).has_value());
    const svc::ClockStatus empty{ClockState::NotSynced, {}, {}};
    EXPECT_EQ(clock.status(atMs(kTakenAtMs)), empty);
}

// uses-cert: stamp GOLD 2531-73C5-DBBE-F363
TEST(Clock, GivesTheTimeOfRomeFromTheSample)
{
    svc::Clock clock;
    give(clock);
    EXPECT_EQ(clock.now(atMs(kTakenAtMs)), localAt(kWednesday, kThirteen, 0));
    EXPECT_EQ(clock.now(atMs(kOneMinuteLaterMs)),
              localAt(kWednesday, kThirteen, 1));
}

// uses-cert: stamp GOLD 7903-A117-1D8A-BA35
TEST(Clock, AddsOnlyWholeSecondsElapsed)
{
    svc::Clock clock;
    give(clock);
    EXPECT_EQ(clock.utc(atMs(kJustBeforeOneSecondMs)),
              utcOf(kWednesdayNoonUtc));
    EXPECT_EQ(clock.utc(atMs(kOneSecondLaterMs)),
              utcOf(kWednesdayNoonUtc + 1));
    EXPECT_EQ(clock.utc(atMs(kBeforeTheSampleMs)),
              utcOf(kWednesdayNoonUtc - 1));
}

// uses-cert: stamp GOLD 8360-304E-1822-86B0
TEST(Clock, CountsBeyondTheWrapOfThirtyTwoBits)
{
    svc::Clock clock;
    give(clock);
    EXPECT_EQ(clock.utc(atMs(kPastTheWrapMs)),
              utcOf(kWednesdayNoonUtc + kPastTheWrapSeconds));
}

// uses-cert: stamp GOLD 1530-9005-8494-E07D
TEST(Clock, IsSyncedWithTheSourceAndAgeOfTheSample)
{
    svc::Clock clock;
    give(clock);
    const svc::ClockStatus fresh{ClockState::Synced, TimeSource::Network,
                                 core::Delay<core::s>{1}};
    EXPECT_EQ(clock.status(atMs(kOneSecondLaterMs)), fresh);
}

// uses-cert: stamp GOLD C7F6-8172-E6AF-F7DE
TEST(Clock, NeverShowsANegativeAge)
{
    svc::Clock clock;
    give(clock);
    EXPECT_EQ(clock.status(atMs(kBeforeTheSampleMs)).age,
              core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD BAB3-53E2-A2CE-C9DC
TEST(Clock, KeepsTheBetterSampleAfterARefusal)
{
    svc::Clock clock;
    give(clock);
    const auto refused =
        clock.offer(sampleOf(TimeSource::Dab, kOneSecondLaterMs));
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), svc::SyncRefusal::BetterSourceActive);
    EXPECT_EQ(clock.status(atMs(kOneSecondLaterMs)).source,
              TimeSource::Network);
}

// uses-cert: stamp GOLD 33D7-5CB6-BC1C-7B6A
TEST(Clock, HoldsOverAfterSixSilentHours)
{
    svc::Clock clock;
    give(clock);
    const svc::ClockStatus before{ClockState::Synced, TimeSource::Network,
                                  core::Delay<core::s>{
                                      kJustBeforeExpirySeconds}};
    EXPECT_EQ(clock.status(atMs(kJustBeforeExpiryMs)), before);
    const svc::ClockStatus after{ClockState::Holdover, TimeSource::Network,
                                 core::Delay<core::s>{kExpirySeconds}};
    EXPECT_EQ(clock.status(atMs(kExpiryMs)), after);
    EXPECT_TRUE(clock.now(atMs(kExpiryMs)).has_value());
}

// uses-cert: stamp GOLD 4A57-A1EA-D91E-A204
TEST(Clock, IsSyncedAgainAfterANewSample)
{
    svc::Clock clock;
    give(clock);
    ASSERT_TRUE(clock.offer(sampleOf(TimeSource::Network, kExpiryMs)));
    const svc::ClockStatus fresh{ClockState::Synced, TimeSource::Network,
                                 core::Delay<core::s>{0}};
    EXPECT_EQ(clock.status(atMs(kExpiryMs)), fresh);
}

// uses-cert: stamp GOLD 29EE-0A90-F955-2C90
TEST(Clock, IsSharedBetweenAWriterAndAReader)
{
    svc::Clock clock;
    std::thread writer([&clock] {
        for (int round = 0; round < kConcurrentRounds; ++round) {
            static_cast<void>(clock.offer(
                sampleOf(TimeSource::Network, kTakenAtMs + round)));
        }
    });
    for (int round = 0; round < kConcurrentRounds; ++round) {
        static_cast<void>(clock.status(atMs(kOneMinuteLaterMs)));
    }
    writer.join();
    EXPECT_EQ(clock.status(atMs(kOneMinuteLaterMs)).state,
              ClockState::Synced);
}

}  // namespace
