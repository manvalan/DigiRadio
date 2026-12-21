// uses-cert: stamp-file GOLD AA68-4F18-46FE-FFC9
/// @file
/// Tests of the sleep timer.
#include <gtest/gtest.h>

#include "sleep_test_constants.hpp"
#include "svc/sleep_timer.hpp"

namespace {

using namespace svc_test;
using svc::SleepError;
using svc::SleepTimer;

// uses-cert: stamp GOLD 7014-B7F9-93F7-D7B5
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

}  // namespace
