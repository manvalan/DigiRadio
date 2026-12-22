// uses-cert: stamp-file GOLD 7A6F-2908-9E82-A6F1
/// @file
/// Host tests of the decoder, the FIFO reader and the session.

#include <gtest/gtest.h>

#include <string>

#include "radio/rds_session.hpp"
#include "rds_fifo.hpp"
#include "tuner_rig.hpp"

namespace {

/// A session over a chip that runs FM.
// uses-cert: stamp GOLD 8D2F-57C2-1FA2-C050
struct Rig {
    radio_test::TunerRig chip{radio::BootState::booted(radio::Band::Fm)};
    radio::RdsSession session{chip.transport, chip.boot, chip.stc};
};

/// The read instant of the tests.
constexpr core::Instant<core::ms> kNow{core::Delay<core::ms>{0}};

/// The name of the snapshot, or "-".
// uses-cert: stamp GOLD CFE1-256D-EEFB-97D3
std::string nameOf(const radio::RdsSession& session)
{
    const auto name = session.snapshot().name;
    return name ? std::string(name->view()) : std::string("-");
}

}  // namespace

/// One turn reads the whole FIFO and stops at its last group.
// uses-cert: stamp GOLD ADDD-6FB2-258C-F46A
TEST(RdsSession, DrainsTheFifo)
{
    Rig rig;
    radio_test::queueName(rig.chip.spi, "RADIO101");
    ASSERT_TRUE(rig.session.poll(kNow).has_value());
    EXPECT_EQ(rig.chip.writes().size(), radio_test::kNameGroups);
    EXPECT_EQ(rig.chip.writes().front(),
              radio_test::bytesOf(radio_test::kRdsStatusAck));
    EXPECT_EQ(nameOf(rig.session), "RADIO101");
    const auto snapshot = rig.session.snapshot();
    ASSERT_TRUE(snapshot.station.programId.has_value());
    EXPECT_EQ(snapshot.station.programId->value(), radio_test::kPi);
    EXPECT_EQ(snapshot.sync, radio::RdsSync::Locked);
    EXPECT_EQ(rig.session.stats().read, radio_test::kNameGroups);
}

/// An empty FIFO is read once and consumes nothing.
// uses-cert: stamp GOLD 2A44-8E8F-87BB-2C7E
TEST(RdsSession, EmptyFifoReadsOnce)
{
    Rig rig;
    radio_test::queueReply(rig.chip.spi, {}, 0, 0);
    ASSERT_TRUE(rig.session.poll(kNow).has_value());
    EXPECT_EQ(rig.chip.writes().size(), 1);
    EXPECT_EQ(rig.session.stats().read, 0);
    EXPECT_EQ(rig.session.snapshot().sync, radio::RdsSync::Lost);
}

/// A FIFO that never empties is read 25 times; losses are counted.
// uses-cert: stamp GOLD 9F6E-86BD-BE37-FAAE
TEST(RdsSession, LimitAndLoss)
{
    Rig rig;
    radio_test::queueReply(rig.chip.spi, {radio_test::kWords, 0}, 2,
                           radio_test::kFlagLost);
    ASSERT_TRUE(rig.session.poll(kNow).has_value());
    EXPECT_EQ(rig.chip.writes().size(), radio::kRdsDrainLimit);
    EXPECT_EQ(rig.session.stats().read, radio::kRdsDrainLimit);
    EXPECT_EQ(rig.session.stats().losses, radio::kRdsDrainLimit);
}

/// A group whose block B is lost is counted and dropped whole.
// uses-cert: stamp GOLD 09CE-CF96-DF5A-7845
TEST(RdsSession, CountsRejectedGroups)
{
    Rig rig;
    radio_test::queueReply(
        rig.chip.spi, {radio_test::kWords, radio_test::kBleBLost}, 1);
    ASSERT_TRUE(rig.session.poll(kNow).has_value());
    EXPECT_EQ(rig.session.stats().rejected, 1);
    EXPECT_FALSE(rig.session.snapshot().station.programId.has_value());
}

/// A bus error fails the turn and keeps the texts.
// uses-cert: stamp GOLD 9BE8-5091-8DFD-3058
TEST(RdsSession, BusErrorKeepsTheTexts)
{
    Rig rig;
    radio_test::queueName(rig.chip.spi, "RADIO101");
    ASSERT_TRUE(rig.session.poll(kNow).has_value());
    rig.chip.spi.breakBus();
    EXPECT_EQ(rig.session.poll(kNow).error(), radio::RadioError::Bus);
    EXPECT_EQ(nameOf(rig.session), "RADIO101");
}

/// reset() leaves nothing of the station.
// uses-cert: stamp GOLD 233F-DF06-C46B-5F50
TEST(RdsSession, ResetForgets)
{
    Rig rig;
    radio_test::queueName(rig.chip.spi, "RADIO101");
    ASSERT_TRUE(rig.session.poll(kNow).has_value());
    rig.session.reset();
    EXPECT_EQ(nameOf(rig.session), "-");
    EXPECT_FALSE(rig.session.snapshot().station.programId.has_value());
    EXPECT_EQ(rig.session.snapshot().sync, radio::RdsSync::Lost);
}

/// Outside the FM band no byte goes on the bus.
// uses-cert: stamp GOLD 2020-4715-A2A0-1556
TEST(RdsSession, WrongBandUsesNoBus)
{
    radio_test::TunerRig chip{radio::BootState::booted(radio::Band::Dab)};
    radio::RdsSession session{chip.transport, chip.boot, chip.stc};
    EXPECT_EQ(session.poll(kNow).error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(chip.spi.transfers().empty());
}

/// A new RadioText drops the tags of the old one.
// uses-cert: stamp GOLD 62C9-F1A6-CD6E-BF1F
TEST(RdsDecoder, NewTextDropsTheTags)
{
    radio::RdsDecoder decoder;
    decoder.apply(radio_test::odaGroup(radio_test::kRtPlusAid), kNow);
    for (std::size_t i = 0; i * radio_test::kRtWidthA <
                            radio_test::kSongText.size(); ++i) {
        decoder.apply(radio_test::rtGroup(radio_test::kSongText, i), kNow);
    }
    decoder.apply(radio_test::plusGroup(radio_test::kSongTags), kNow);
    EXPECT_TRUE(decoder.snapshot().item.title.has_value());
    decoder.apply(radio_test::rtGroup(radio_test::kSongText, 0,
                                      radio_test::RtFlag::Second),
                  kNow);
    EXPECT_FALSE(decoder.snapshot().text.has_value());
    EXPECT_FALSE(decoder.snapshot().item.title.has_value());
}
