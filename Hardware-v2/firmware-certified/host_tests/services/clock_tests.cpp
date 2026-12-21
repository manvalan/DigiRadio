// uses-cert: stamp-file GOLD 4582-616E-D9FD-929E
/// @file
/// Tests of the clock that needs a synchronization.
#include <gtest/gtest.h>

#include "clock_test_constants.hpp"
#include "svc/clock.hpp"

namespace {

using namespace svc_test;
using svc::ClockError;
using svc::ClockState;

// uses-cert: stamp GOLD 5494-EBCF-F345-FC00
TEST(Clock, GivesNoTimeBeforeTheSynchronization)
{
    const svc::Clock clock;
    EXPECT_EQ(clock.state(), ClockState::NotSynced);
    const auto now = clock.now(kLeapDayNoon);
    ASSERT_FALSE(now.has_value());
    EXPECT_EQ(now.error(), ClockError::NotSynced);
}

}  // namespace
