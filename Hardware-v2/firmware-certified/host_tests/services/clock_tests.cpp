// uses-cert: stamp-file GOLD C7D4-1220-C41A-839F
/// @file
/// Tests of the clock that needs a synchronization.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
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

// uses-cert: stamp GOLD 75EA-6A31-AF31-9765
TEST(Clock, GivesTheTimeOfRomeOnceSynchronized)
{
    svc::Clock clock;
    clock.markSynced();
    EXPECT_EQ(clock.state(), ClockState::Synced);
    const auto now = clock.now(kLeapDayNoon);
    ASSERT_TRUE(now.has_value());
    EXPECT_EQ(*now, (svc::LocalTime{kTuesday, kThirteen, 0}));
}

}  // namespace
