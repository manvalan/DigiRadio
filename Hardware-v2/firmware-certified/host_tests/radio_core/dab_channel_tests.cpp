// uses-cert: stamp-file GOLD 4B53-8C1C-B9B2-2E57
/// @file
/// Host tests of the Band III channel value.

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "radio/dab_channel.hpp"

namespace {

using radio::DabChannel;

// uses-cert: stamp GOLD 45C7-2A71-B4A5-8764
TEST(DabChannel, refusesAnIndexPastThePlan)
{
    const auto channel = DabChannel::fromIndex(radio_test::kPastLastIndex);
    ASSERT_FALSE(channel.has_value());
    EXPECT_EQ(channel.error(), radio::RadioError::BadArgument);
}

// uses-cert: stamp GOLD 7455-DB04-A601-4876
TEST(DabChannel, keepsAnIndexOfThePlan)
{
    const auto channel = DabChannel::fromIndex(radio_test::kLastIndex);
    ASSERT_TRUE(channel.has_value());
    EXPECT_EQ(channel->index(),
              radio::DabChannelIndex{radio_test::kLastIndex});
}

// uses-cert: stamp GOLD 910F-5A21-096B-50C9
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
// uses-cert: stamp GOLD E081-356C-4EBF-2CA5
TEST(DabChannel, ComparesByPosition)
{
    const auto first = DabChannel::fromIndex(radio_test::kFirstIndex);
    const auto last = DabChannel::fromIndex(radio_test::kLastIndex);
    EXPECT_EQ(*first, *DabChannel::fromIndex(radio_test::kFirstIndex));
    EXPECT_NE(*first, *last);
}
