// uses-cert: stamp-file GOLD 6F96-C755-D24C-3812
/// @file
/// Tests of the clock that needs a synchronization.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "local_time_values.hpp"
#include "svc/clock.hpp"

namespace {

using namespace svc_test;
using svc::ClockError;
using svc::ClockState;

// uses-cert: stamp GOLD 3BFB-15AB-C3CB-DF49
TEST(Clock, GivesNoTimeBeforeTheSynchronization)
{
    const svc::Clock clock;
    EXPECT_EQ(clock.state(), ClockState::NotSynced);
    const auto now = clock.now(kLeapDayNoon);
    ASSERT_FALSE(now.has_value());
    EXPECT_EQ(now.error(), ClockError::NotSynced);
}

// uses-cert: stamp GOLD 9DDC-CC54-38F2-4E0C
TEST(Clock, GivesTheTimeOfRomeOnceSynchronized)
{
    svc::Clock clock;
    clock.markSynced();
    EXPECT_EQ(clock.state(), ClockState::Synced);
    const auto now = clock.now(kLeapDayNoon);
    ASSERT_TRUE(now.has_value());
    EXPECT_EQ(*now, localAt(kTuesday, kThirteen, 0));
}

}  // namespace
