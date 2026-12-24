// uses-cert: stamp-file GOLD 6ADA-4D1F-12DC-3863
/// @file
/// Host tests of the DAB tuner: frequency list and tune.

#include <gtest/gtest.h>

#include "dab_test_constants.hpp"
#include "dab_tuner_rig.hpp"

namespace {

using radio_test::DabRig;

/// The last channel of the plan.
// uses-cert: stamp GOLD B587-315A-9F7E-3EE0
radio::DabChannel lastChannel()
{
    return *radio::DabChannel::fromIndex(radio_test::kLastIndex);
}

/// Replies of a tune that works: clear, tune, STC, status command, status.
// uses-cert: stamp GOLD 76EC-D925-2905-325C
void scriptGoodTune(radio_test::FakeRadioSpi& spi)
{
    spi.addReply(radio_test::kStcPending, 2);
    spi.addReply(radio_test::kStcPending);
    spi.addReply(radio_test::kStcDone);
    spi.addReply(radio_test::kStcPending);
    spi.addReply(radio_test::kDigradReply);
}

}  // namespace

/// The whole plan goes to the chip in one command.
// uses-cert: stamp GOLD 9AF3-B5F8-0C61-0D74
TEST(DabTuner, SetFrequencyListSendsThePlan)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    ASSERT_TRUE(rig.tuner.setFrequencyList().has_value());
    const auto written = rig.chip.writes();
    ASSERT_EQ(written.size(), 1);
    ASSERT_EQ(written[0].size(), radio_test::kFreqListSize);
    EXPECT_TRUE(std::equal(radio_test::kFreqListStart.begin(),
                           radio_test::kFreqListStart.end(),
                           written[0].begin()));
}

/// Clear the old STC, tune, wait, then read and acknowledge.
// uses-cert: stamp GOLD F1EB-29DF-2E3F-A98B
TEST(DabTuner, TuneSendsTheCommandsInOrder)
{
    DabRig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(lastChannel()).has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kDigradAckBytes),
        radio_test::bytesOf(radio_test::kTuneLastBytes),
        radio_test::bytesOf(radio_test::kDigradAckBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
}

/// The measure of the tune is what signal() answers.
// uses-cert: stamp GOLD 6CCA-3E40-3FA6-3E2E
TEST(DabTuner, TuneStoresTheSignal)
{
    DabRig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(lastChannel()).has_value());
    const auto signal = rig.tuner.signal();
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(signal->levels.rssi.dbuv, radio_test::kRssi);
    EXPECT_EQ(signal->fic.quality, radio_test::kFicQuality);
    EXPECT_EQ(signal->lock.validity, radio::SignalValidity::Valid);
    EXPECT_EQ(signal->lock.tunedIndex, radio_test::kTunedIndex);
}

/// Without FIC quality the measure is not valid.
// uses-cert: stamp GOLD 5668-B107-EE3F-D31D
TEST(DabTuner, NoFicQualityIsNotValid)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending, 2);
    rig.chip.spi.addReply(radio_test::kStcDone);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kDigradNoSignalReply);
    ASSERT_TRUE(rig.tuner.tune(lastChannel()).has_value());
    ASSERT_TRUE(rig.tuner.signal().has_value());
    EXPECT_EQ(rig.tuner.signal()->lock.validity,
              radio::SignalValidity::Invalid);
}

/// No STC: Timeout and no measure, not even the one of before.
// uses-cert: stamp GOLD 72B2-A012-E8B7-4F9C
TEST(DabTuner, StcTimeoutInvalidatesTheSignal)
{
    DabRig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(lastChannel()).has_value());
    rig.chip.spi.addReply(radio_test::kStcPending,
                          radio_test::kMoreThanOneTimeout);
    const auto result = rig.tuner.tune(lastChannel());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_FALSE(rig.tuner.signal().has_value());
}

/// A chip that has not booted is not touched.
// uses-cert: stamp GOLD 01AB-E40A-EBCA-0186
TEST(DabTuner, NotBootedUsesNoBus)
{
    DabRig rig{radio::BootState{}};
    const auto listed = rig.tuner.setFrequencyList();
    const auto tuned = rig.tuner.tune(lastChannel());
    ASSERT_FALSE(listed.has_value());
    ASSERT_FALSE(tuned.has_value());
    EXPECT_EQ(listed.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(tuned.error(), radio::RadioError::NotBooted);
    EXPECT_TRUE(rig.chip.spi.transfers().empty());
}

/// Neither is a chip that runs the FM application.
// uses-cert: stamp GOLD F796-9495-7421-0EC3
TEST(DabTuner, WrongBandUsesNoBus)
{
    DabRig rig{radio::BootState::booted(radio::Band::Fm)};
    const auto listed = rig.tuner.setFrequencyList();
    const auto tuned = rig.tuner.tune(lastChannel());
    ASSERT_FALSE(listed.has_value());
    ASSERT_FALSE(tuned.has_value());
    EXPECT_EQ(listed.error(), radio::RadioError::WrongBand);
    EXPECT_EQ(tuned.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(rig.chip.spi.transfers().empty());
}

/// ERR_CMD on the tune command.
// uses-cert: stamp GOLD 0A90-E19E-33ED-C2BC
TEST(DabTuner, RefusedTuneIsCommandRejected)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kRefused);
    const auto result = rig.tuner.tune(lastChannel());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::CommandRejected);
}

/// A mute chip never tunes.
// uses-cert: stamp GOLD 7260-45F9-A129-8F28
TEST(DabTuner, MuteChipIsChipMute)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kSilent);
    const auto result = rig.tuner.tune(lastChannel());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
}

/// Refresh reads the status again, keeping STC, without tuning.
// uses-cert: stamp GOLD D165-216B-637E-F590
TEST(DabTuner, RefreshReadsTheSignalAgain)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kDigradReply);
    ASSERT_TRUE(rig.tuner.refresh().has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kDigradKeepBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
    ASSERT_TRUE(rig.tuner.signal().has_value());
    EXPECT_EQ(rig.tuner.signal()->levels.rssi.dbuv, radio_test::kRssi);
}
