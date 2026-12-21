// uses-cert: stamp-file GOLD 0914-83B6-2D22-D832
/// @file
/// Host tests of the reading of the Si4684 reply bytes.

#include <algorithm>
#include <cstdint>

#include <gtest/gtest.h>

#include "radio/si_reply.hpp"
#include "radio_test_constants.hpp"

/// The lead-in byte is skipped and the status and payload are split.
// uses-cert: stamp GOLD 3CCA-C446-7474-B7FB
TEST(SiReply, SplitsStatusAndPayload)
{
    const auto reply = radio::SiReply::parse(radio_test::kReadyReply);
    ASSERT_TRUE(reply.has_value());
    EXPECT_EQ(reply->status()[1], radio_test::kStatus1);
    EXPECT_TRUE(std::ranges::equal(reply->payload(),
                                   radio_test::kReadyPayload));
    EXPECT_TRUE(reply->accepted().has_value());
}

/// With CTS low the chip is not ready: the caller must wait and read again.
// uses-cert: stamp GOLD 8CD2-7BCE-CB9E-2926
TEST(SiReply, CtsLowMeansNotReady)
{
    const auto reply = radio::SiReply::parse(radio_test::kBusyReply);
    ASSERT_TRUE(reply.has_value());
    ASSERT_FALSE(reply->accepted().has_value());
    EXPECT_EQ(reply->accepted().error(), radio::RadioError::NotReady);
}

/// ERR_CMD with CTS means the chip refused the command.
// uses-cert: stamp GOLD B153-E760-2BC7-0B64
TEST(SiReply, ErrCmdMeansRejected)
{
    const auto reply = radio::SiReply::parse(radio_test::kRejectedReply);
    ASSERT_TRUE(reply.has_value());
    ASSERT_FALSE(reply->accepted().has_value());
    EXPECT_EQ(reply->accepted().error(),
              radio::RadioError::CommandRejected);
}

/// A bus that reads all ones is a mute chip, never a ready one.
// uses-cert: stamp GOLD B458-3C44-C264-1134
TEST(SiReply, AllOnesIsAMuteChip)
{
    const auto reply = radio::SiReply::parse(radio_test::kMuteReply);
    ASSERT_FALSE(reply.has_value());
    EXPECT_EQ(reply.error(), radio::RadioError::ChipMute);
}

/// A reply cut inside the status bytes is refused.
// uses-cert: stamp GOLD 856B-709D-44C4-EBAE
TEST(SiReply, ShortReplyIsBad)
{
    const auto reply = radio::SiReply::parse(radio_test::kShortReply);
    ASSERT_FALSE(reply.has_value());
    EXPECT_EQ(reply.error(), radio::RadioError::BadReply);
}
