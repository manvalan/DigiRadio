// uses-cert: stamp-file GOLD 9814-B76D-8705-1EF3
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

// uses-cert: stamp GOLD 4EAA-1CAA-3492-747F
TEST(DabChannel, keepsAnIndexOfThePlan)
{
    const auto channel = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(channel.has_value());
    EXPECT_EQ(channel->index(),
              radio::DabChannelIndex{radio_test::kLastIndex});
}

// uses-cert: stamp GOLD 8AB4-58A4-89D9-530C
TEST(DabChannel, knowsItsNameAndFrequency)
{
    const auto first = DabChannel::fromIndex(radio_test::kFirstIndex);
    const auto last = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(last.has_value());
    EXPECT_EQ(first->name(), radio_test::kFirstName);
    EXPECT_EQ(first->frequency(), radio_test::kFirstKhz);
    EXPECT_EQ(last->name(), radio_test::kLastName);
    EXPECT_EQ(last->frequency(), radio_test::kLastKhz);
}

}  // namespace

/// Two channels are equal when they are the same position.
// uses-cert: stamp GOLD E355-79AF-A390-EAE7
TEST(DabChannel, ComparesByPosition)
{
    const auto first = DabChannel::fromIndex(radio_test::kFirstIndex);
    const auto last = DabChannel::fromIndex(radio_test::kLastIndex);
    EXPECT_EQ(*first, *DabChannel::fromIndex(radio_test::kFirstIndex));
    EXPECT_NE(*first, *last);
}
