// uses-cert: stamp-file GOLD 9064-359C-1EA4-4EF7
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

// uses-cert: stamp GOLD 54FF-7F99-8CF2-B3F8
TEST(DabChannel, knowsItsNameAndFrequency)
{
    const auto first = DabChannel::fromIndex(radio_test::kFirstIndex);
    const auto last = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(last.has_value());
    EXPECT_EQ(first->name(), radio_test::kFirstName);
    EXPECT_EQ(first->kilohertz(), radio_test::kFirstKhz);
    EXPECT_EQ(last->name(), radio_test::kLastName);
    EXPECT_EQ(last->kilohertz(), radio_test::kLastKhz);
}

}  // namespace
