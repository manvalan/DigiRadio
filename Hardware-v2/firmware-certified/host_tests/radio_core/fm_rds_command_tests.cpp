// uses-cert: stamp-file GOLD BEA7-D4E4-D312-6886
/// @file
/// Host tests of FM_RDS_STATUS and of the RDS group.

#include <gtest/gtest.h>

#include <algorithm>

#include "radio/fm_rds_command.hpp"
#include "rds_frames.hpp"

namespace {

constexpr radio_test::RdsFrame kFrame{radio_test::kWords,
                                      radio_test::kBleRising};

/// The parse of a reply.
// uses-cert: stamp GOLD 7DC2-DE5B-16D4-0551
radio::RadioResult<radio::FmRdsReply> parsed(std::span<const std::uint8_t> raw)
{
    const auto reply = radio::SiReply::parse(raw);
    return radio::parseFmRds(*reply);
}

}  // namespace

/// INTACK only when asked; never STATUSONLY or MTFIFO.
// uses-cert: stamp GOLD 7BF8-1E44-E3DD-D98A
TEST(FmRdsStatus, CommandBytes)
{
    const auto keep = radio::fmRdsStatus(radio::RdsIrq::Keep);
    const auto ack = radio::fmRdsStatus(radio::RdsIrq::Acknowledge);
    EXPECT_TRUE(std::ranges::equal(keep.bytes(), radio_test::kRdsStatusKeep));
    EXPECT_TRUE(std::ranges::equal(ack.bytes(), radio_test::kRdsStatusAck));
}

/// Blocks, type and the quality of each block: BLE 0, 1, 2 and 3.
// uses-cert: stamp GOLD 28C6-50B7-756A-D269
TEST(RdsGroup, ReadsBlocksAndQuality)
{
    const radio::RdsGroup group = radio_test::groupOf(kFrame);
    EXPECT_EQ(group.word(radio::RdsBlockId::A).value, radio_test::kWords[0]);
    EXPECT_EQ(group.word(radio::RdsBlockId::D).value,
              radio_test::kWords.back());
    EXPECT_EQ(group.code().value, radio_test::kWordsCode);
    EXPECT_EQ(group.quality(radio::RdsBlockId::A),
              radio::BlockQuality::Clean);
    EXPECT_EQ(group.quality(radio::RdsBlockId::B),
              radio::BlockQuality::Corrected);
    EXPECT_EQ(group.quality(radio::RdsBlockId::C),
              radio::BlockQuality::Rejected);
    EXPECT_EQ(group.quality(radio::RdsBlockId::D),
              radio::BlockQuality::Rejected);
}

/// A reply with groups carries the oldest one.
// uses-cert: stamp GOLD 1964-1884-FAF7-1281
TEST(ParseFmRds, ReadsStateAndGroup)
{
    const auto read = parsed(radio_test::rdsReply(
        kFrame, 2, radio_test::kFlagSync | radio_test::kFlagLost));
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->sync, radio::RdsSync::Locked);
    EXPECT_EQ(read->loss, radio::RdsLoss::Lost);
    EXPECT_EQ(read->used, 2);
    ASSERT_TRUE(read->group.has_value());
    EXPECT_EQ(read->group->code().value, radio_test::kWordsCode);
}

/// An empty FIFO has no group.
// uses-cert: stamp GOLD F06A-499B-27C9-51AA
TEST(ParseFmRds, EmptyFifoHasNoGroup)
{
    const auto read = parsed(radio_test::rdsReply(kFrame, 0, 0));
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->sync, radio::RdsSync::Lost);
    EXPECT_EQ(read->loss, radio::RdsLoss::None);
    EXPECT_FALSE(read->group.has_value());
}

/// A short reply, an impossible count and a refused command are errors.
// uses-cert: stamp GOLD 5B39-A3B7-40A9-8281
TEST(ParseFmRds, RefusesBadReplies)
{
    const auto whole = radio_test::rdsReply(kFrame, 1, 0);
    const auto shortOne = std::span(whole).first(whole.size() - 1);
    EXPECT_EQ(parsed(shortOne).error(), radio::RadioError::BadReply);
    const auto many =
        radio_test::rdsReply(kFrame, radio_test::kBeyondFifo, 0);
    EXPECT_EQ(parsed(many).error(), radio::RadioError::BadReply);
    auto refused = whole;
    refused[1] |= radio_test::kReplyErr;
    EXPECT_EQ(parsed(refused).error(), radio::RadioError::CommandRejected);
}
