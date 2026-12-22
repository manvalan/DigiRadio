// uses-cert: stamp-file GOLD EB25-8F16-BE14-63B0
/// @file
/// Host tests of the linking parsers, store and reader.

#include <gtest/gtest.h>

#include <span>
#include <variant>

#include "dab_tuner_rig.hpp"
#include "linking_test_constants.hpp"
#include "radio/dab_link_reader.hpp"
#include "radio/tuner_link.hpp"

namespace {

using namespace radio_test;

/// The reply of these bytes.
// uses-cert: stamp GOLD ED98-2DEF-CF12-0E4C
radio::SiReply replyOf(std::span<const std::uint8_t> raw)
{
    return radio::SiReply::parse(raw).value();
}

// uses-cert: stamp GOLD B1C0-0550-1B76-E6B4
radio::DabChannel channel(std::size_t index)
{
    return radio::DabChannel::fromIndex(index).value();
}

/// A store with these linking and frequency replies.
// uses-cert: stamp GOLD 3C80-B616-2C32-68BB
radio::DabLinkStore storeOf(std::span<const std::uint8_t> linking,
                            std::span<const std::uint8_t> frequencies)
{
    radio::DabLinkStore store;
    store.forService(radio::DabServiceId{kLinkedSid});
    store.keep(radio::parseServiceLinking(replyOf(linking)).value());
    store.keep(radio::parseOeServices(replyOf(kOeReply)).value());
    store.keep(radio::parseFreqInfo(replyOf(frequencies)).value());
    return store;
}

// uses-cert: stamp GOLD 5ACC-015A-642D-2D51
TEST(DabLinking, ReadsSegmentsAndRefusesACutOne)
{
    const auto sets = radio::parseServiceLinking(replyOf(kLinkingReply));
    ASSERT_TRUE(sets);
    ASSERT_EQ(sets->size(), kTwoSets);
    EXPECT_EQ(sets->at(0).kind, radio::LinkKind::RdsPi);
    EXPECT_EQ(sets->at(0).activation, radio::LinkActivation::Active);
    EXPECT_EQ(sets->at(1).hardness, radio::LinkHardness::Hard);
    EXPECT_FALSE(radio::parseServiceLinking(replyOf(kCutLinkingReply)));
}

// uses-cert: stamp GOLD B8FE-AE9B-6AF4-A4CC
TEST(DabLinking, FrequencyLengthInEntriesOrBytes)
{
    const auto counted = radio::parseFreqInfo(replyOf(kFreqReply));
    const auto measured = radio::parseFreqInfo(replyOf(kFreqBytesReply));
    ASSERT_TRUE(counted);
    ASSERT_TRUE(measured);
    EXPECT_EQ(counted->size(), kThreeEntries);
    EXPECT_EQ(measured->size(), kThreeEntries);
}

/// The same service first, then the linked one, then FM.
// uses-cert: stamp GOLD 96DB-BC01-190C-8C78
TEST(DabLinkStore, OrdersDabBeforeFm)
{
    const auto found = storeOf(kLinkingReply, kFreqReply)
                           .candidates(channel(kHereChannel));
    ASSERT_EQ(found.size(), kAllCandidates);
    const radio::DabCandidate same{channel(kSameChannel),
                                   radio::DabServiceId{kLinkedSid}};
    EXPECT_EQ(found.at(0), radio::FollowCandidate{same});
    const auto* fm = std::get_if<radio::FmCandidate>(
        &found.at(kAllCandidates - 1));
    ASSERT_NE(fm, nullptr);
    EXPECT_EQ(fm->pi.value(), kLinkedPi);
    EXPECT_EQ(fm->frequency.frequency(), kLinkedFm);
}

// uses-cert: stamp GOLD 15F6-6C24-CCB4-0342
TEST(DabLinkStore, DeadLinkForbidsFm)
{
    const auto found = storeOf(kDeadLinkReply, kFreqReply)
                           .candidates(channel(kHereChannel));
    for (std::size_t at = 0; at < found.size(); ++at) {
        EXPECT_FALSE(std::holds_alternative<radio::FmCandidate>(
            found.at(at)));
    }
}

// uses-cert: stamp GOLD DC7C-6294-2246-C332
TEST(DabLinkStore, ImplicitPiWhenNoSetNamesFm)
{
    const auto found = storeOf(kNoSetsReply, kImplicitFreqReply)
                           .candidates(channel(kHereChannel));
    ASSERT_EQ(found.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<radio::FmCandidate>(found.at(0)));
}

// uses-cert: stamp GOLD 1C02-3379-C0FA-800D
TEST(DabLinkStore, ANewServiceForgetsTheOldOne)
{
    radio::DabLinkStore store = storeOf(kLinkingReply, kFreqReply);
    store.forService(radio::DabServiceId{kOtherSid});
    EXPECT_EQ(store.candidates(channel(kHereChannel)).size(), 0U);
}

// uses-cert: stamp GOLD F64C-D7D0-A915-BDEC
TEST(DabLinkReader, AsksForTheEventsThenReadsThreeReplies)
{
    DabRig rig;
    rig.chip.spi.addReply(kStcPending);
    rig.chip.spi.addReply(kStcPending);
    rig.chip.spi.addReply(kLinkingReply);
    rig.chip.spi.addReply(kStcPending);
    rig.chip.spi.addReply(kOeReply);
    rig.chip.spi.addReply(kStcPending);
    rig.chip.spi.addReply(kFreqReply);
    radio::TunerLink link{rig.chip.transport, rig.chip.boot, rig.chip.stc,
                          radio::Band::Dab};
    radio::DabLinkStore store;
    radio::DabLinkReader reader;
    ASSERT_TRUE(reader.read(link, radio::DabServiceId{kLinkedSid}, store));
    EXPECT_EQ(rig.chip.writes().size(), kAllCandidates);
    EXPECT_EQ(store.candidates(channel(kHereChannel)).size(),
              kAllCandidates);
}

}  // namespace
