// uses-cert: stamp-file GOLD D414-CF44-C569-08C9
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
// uses-cert: stamp GOLD E215-EA77-F597-687E
void give(svc::Clock& clock)
{
    ASSERT_TRUE(clock.offer(sampleOf(TimeSource::Network, kTakenAtMs)));
}

// uses-cert: stamp GOLD 3936-9172-FF0A-2BBA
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

// uses-cert: stamp GOLD BC94-821A-C1FE-1E07
TEST(Clock, GivesTheTimeOfRomeFromTheSample)
{
    svc::Clock clock;
    give(clock);
    EXPECT_EQ(clock.now(atMs(kTakenAtMs)), localAt(kWednesday, kThirteen, 0));
    EXPECT_EQ(clock.now(atMs(kOneMinuteLaterMs)),
              localAt(kWednesday, kThirteen, 1));
}

// uses-cert: stamp GOLD 5F7D-DA7D-5918-56F4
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

// uses-cert: stamp GOLD 3443-8365-61AC-CF6E
TEST(Clock, CountsBeyondTheWrapOfThirtyTwoBits)
{
    svc::Clock clock;
    give(clock);
    EXPECT_EQ(clock.utc(atMs(kPastTheWrapMs)),
              utcOf(kWednesdayNoonUtc + kPastTheWrapSeconds));
}

// uses-cert: stamp GOLD E8AF-3345-B27C-8921
TEST(Clock, IsSyncedWithTheSourceAndAgeOfTheSample)
{
    svc::Clock clock;
    give(clock);
    const svc::ClockStatus fresh{ClockState::Synced, TimeSource::Network,
                                 core::Delay<core::s>{1}};
    EXPECT_EQ(clock.status(atMs(kOneSecondLaterMs)), fresh);
}

// uses-cert: stamp GOLD B25B-CD01-BE24-1149
TEST(Clock, NeverShowsANegativeAge)
{
    svc::Clock clock;
    give(clock);
    EXPECT_EQ(clock.status(atMs(kBeforeTheSampleMs)).age,
              core::Delay<core::s>{0});
}

// uses-cert: stamp GOLD 8873-F1E4-CBC4-CE0A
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

// uses-cert: stamp GOLD 9184-7372-12A3-F4CC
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

// uses-cert: stamp GOLD D5A8-BCB2-AED0-BE87
TEST(Clock, IsSyncedAgainAfterANewSample)
{
    svc::Clock clock;
    give(clock);
    ASSERT_TRUE(clock.offer(sampleOf(TimeSource::Network, kExpiryMs)));
    const svc::ClockStatus fresh{ClockState::Synced, TimeSource::Network,
                                 core::Delay<core::s>{0}};
    EXPECT_EQ(clock.status(atMs(kExpiryMs)), fresh);
}

// uses-cert: stamp GOLD F7B4-778E-A370-9C4F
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
