// uses-cert: stamp-file GOLD BD82-8F61-2773-36DC
/// @file
/// Host tests of the FM tuner.

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "fm_test_constants.hpp"
#include "radio/fm_tuner.hpp"
#include "tuner_rig.hpp"
#include "tuner_test_constants.hpp"

namespace {

/// A tuner over a chip that runs FM, or the given state.
// uses-cert: stamp GOLD 50E4-3881-5D43-39DA
struct Rig {
    // uses-cert: stamp GOLD 07F1-6B51-7779-BBB6
    explicit Rig(const radio::BootState& state =
                     radio::BootState::booted(radio::Band::Fm)) noexcept
        : chip(state)
    {
    }

    radio_test::TunerRig chip;
    radio::FmTuner tuner{chip.transport, chip.boot, chip.stc};
};

/// The channel of the tests.
// uses-cert: stamp GOLD 4F43-2FAC-8951-0D92
radio::FmFrequency midChannel()
{
    return *radio_test::fmAt(radio_test::kMidKhz);
}

/// Replies of a tune that works: clear, tune, STC, RSQ command, RSQ.
// uses-cert: stamp GOLD D893-71D1-4A2C-00E0
void scriptGoodTune(radio_test::FakeRadioSpi& spi)
{
    spi.addReply(radio_test::kStcPending, 2);
    spi.addReply(radio_test::kStcPending);
    spi.addReply(radio_test::kStcDone);
    spi.addReply(radio_test::kStcPending);
    spi.addReply(radio_test::kRsqReply);
}

}  // namespace

/// Clear the old STC, tune, wait, then read and acknowledge.
// uses-cert: stamp GOLD C907-6F49-485F-8668
TEST(FmTuner, TuneSendsTheCommandsInOrder)
{
    Rig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(midChannel()).has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kRsqClearBytes),
        radio_test::bytesOf(radio_test::kTuneMidBytes),
        radio_test::bytesOf(radio_test::kRsqClearBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
}

/// The measure of the tune is what signal() answers.
// uses-cert: stamp GOLD DA87-EB06-5401-A904
TEST(FmTuner, TuneStoresTheSignal)
{
    Rig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(midChannel()).has_value());
    const auto signal = rig.tuner.signal();
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(signal->rssi.dbuv, radio_test::kRsqRssi);
    EXPECT_EQ(signal->snr.value(), radio_test::kRsqSnr);
    EXPECT_EQ(signal->freqOffset.value(), radio_test::kRsqOffsetPpm);
    EXPECT_EQ(signal->multipath, radio_test::kRsqMultipath);
    EXPECT_EQ(signal->frequency,
              radio_test::kiloHertz(radio_test::kMidKhz));
    EXPECT_EQ(signal->validity, radio::SignalValidity::Valid);
}

/// No STC: Timeout and no measure, not even the one of before.
// uses-cert: stamp GOLD D821-2DE6-A4B4-8C05
TEST(FmTuner, StcTimeoutInvalidatesTheSignal)
{
    Rig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(midChannel()).has_value());
    rig.chip.spi.addReply(radio_test::kStcPending,
                          radio_test::kMoreThanOneTimeout);
    const auto result = rig.tuner.tune(midChannel());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    EXPECT_FALSE(rig.tuner.signal().has_value());
}

/// A chip that has not booted is not touched.
// uses-cert: stamp GOLD 6FBD-8DD9-77C1-35AA
TEST(FmTuner, NotBootedUsesNoBus)
{
    Rig rig{radio::BootState{}};
    const auto tuned = rig.tuner.tune(midChannel());
    const auto read = rig.tuner.refresh();
    ASSERT_FALSE(tuned.has_value());
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(tuned.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(read.error(), radio::RadioError::NotBooted);
    EXPECT_TRUE(rig.chip.spi.transfers().empty());
}

/// Neither is a chip that runs the DAB application.
// uses-cert: stamp GOLD EBDD-248A-D581-B065
TEST(FmTuner, WrongBandUsesNoBus)
{
    Rig rig{radio::BootState::booted(radio::Band::Dab)};
    const auto tuned = rig.tuner.tune(midChannel());
    ASSERT_FALSE(tuned.has_value());
    EXPECT_EQ(tuned.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(rig.chip.spi.transfers().empty());
}

/// ERR_CMD on the tune command.
// uses-cert: stamp GOLD B5E9-2FA6-2BF3-1D8F
TEST(FmTuner, RefusedTuneIsCommandRejected)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kRefused);
    const auto result = rig.tuner.tune(midChannel());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::CommandRejected);
    EXPECT_FALSE(rig.tuner.signal().has_value());
}

/// A mute chip never tunes.
// uses-cert: stamp GOLD 9713-741C-9AB1-B358
TEST(FmTuner, MuteChipIsChipMute)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kSilent);
    const auto result = rig.tuner.tune(midChannel());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
}

/// refresh() reads again without acknowledging or tuning.
// uses-cert: stamp GOLD 5160-4648-5274-B9B5
TEST(FmTuner, RefreshReadsWithoutTuning)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kRsqReply);
    ASSERT_TRUE(rig.tuner.refresh().has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kRsqKeepBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
    ASSERT_TRUE(rig.tuner.signal().has_value());
    EXPECT_EQ(rig.tuner.signal()->rssi.dbuv, radio_test::kRsqRssi);
}

/// A refresh that fails leaves no stale measure.
// uses-cert: stamp GOLD 2DB2-328F-1B1D-C263
TEST(FmTuner, FailedRefreshInvalidatesTheSignal)
{
    Rig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(midChannel()).has_value());
    rig.chip.spi.breakBus();
    const auto result = rig.tuner.refresh();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
    EXPECT_FALSE(rig.tuner.signal().has_value());
}
