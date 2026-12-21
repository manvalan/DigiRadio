// uses-cert: stamp-file GOLD F6DA-1CD1-BB04-6DE0
/// @file
/// Host tests of the Band III channel value.

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_channel.hpp"

namespace {

using radio::DabChannel;

// uses-cert: stamp GOLD 9D1D-ACBB-A41A-D14B
TEST(DabChannel, refusesAnIndexPastThePlan)
{
    const auto channel = DabChannel::fromIndex(radio_test::kPastLastIndex);
    ASSERT_FALSE(channel.has_value());
    EXPECT_EQ(channel.error(), radio::RadioError::BadArgument);
}

// uses-cert: stamp GOLD FD3B-7AB3-63FB-A692
TEST(DabChannel, keepsAnIndexOfThePlan)
{
    const auto channel = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(channel.has_value());
    EXPECT_EQ(channel->index(), radio_test::kLastIndex);
}

}  // namespace
