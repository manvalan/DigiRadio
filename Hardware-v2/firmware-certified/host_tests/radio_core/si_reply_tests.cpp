// uses-cert: stamp-file GOLD 6DEC-0FD3-8CB8-90B8
/// @file
/// Host tests of the reading of the Si4684 reply bytes.

#include <algorithm>
#include <cstdint>

#include <gtest/gtest.h>

#include "radio/si_reply.hpp"
#include "radio_test_constants.hpp"

/// The lead-in byte is skipped and the status and payload are split.
// uses-cert: stamp GOLD 1006-612A-8424-DC85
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
// uses-cert: stamp GOLD 684F-548B-8ED7-799B
TEST(SiReply, CtsLowMeansNotReady)
{
    const auto reply = radio::SiReply::parse(radio_test::kBusyReply);
    ASSERT_TRUE(reply.has_value());
    ASSERT_FALSE(reply->accepted().has_value());
    EXPECT_EQ(reply->accepted().error(), radio::RadioError::NotReady);
}

/// ERR_CMD with CTS means the chip refused the command.
// uses-cert: stamp GOLD EC66-C94C-169C-56F9
TEST(SiReply, ErrCmdMeansRejected)
{
    const auto reply = radio::SiReply::parse(radio_test::kRejectedReply);
    ASSERT_TRUE(reply.has_value());
    ASSERT_FALSE(reply->accepted().has_value());
    EXPECT_EQ(reply->accepted().error(),
              radio::RadioError::CommandRejected);
}

/// A bus that reads all ones is a mute chip, never a ready one.
// uses-cert: stamp GOLD 97C1-068B-CFF0-F484
TEST(SiReply, AllOnesIsAMuteChip)
{
    const auto reply = radio::SiReply::parse(radio_test::kMuteReply);
    ASSERT_FALSE(reply.has_value());
    EXPECT_EQ(reply.error(), radio::RadioError::ChipMute);
}

/// A reply cut inside the status bytes is refused.
// uses-cert: stamp GOLD D83A-D9DB-C70F-10FB
TEST(SiReply, ShortReplyIsBad)
{
    const auto reply = radio::SiReply::parse(radio_test::kShortReply);
    ASSERT_FALSE(reply.has_value());
    EXPECT_EQ(reply.error(), radio::RadioError::BadReply);
}
