// uses-cert: stamp-file GOLD 0A23-D921-C081-E484
/// @file
/// Host tests of the FM tuner.

#include <cstdint>
#include <optional>
#include <span>

#include <gtest/gtest.h>

#include "fm_acf_state_test_constants.hpp"
#include "fm_test_values.hpp"
#include "fm_test_constants.hpp"
#include "radio/fm_tuner.hpp"
#include "tuner_rig.hpp"
#include "tuner_test_constants.hpp"

namespace {

/// A tuner over a chip that runs FM, or the given state.
// uses-cert: stamp GOLD D7CB-6D27-01A3-DBCB
struct Rig {
    // uses-cert: stamp GOLD 6558-405A-DDE6-E825
    explicit Rig(const radio::BootState& state =
                     radio::BootState::booted(radio::Band::Fm)) noexcept
        : chip(state)
    {
    }

    radio_test::TunerRig chip;
    radio::FmTuner tuner{chip.transport, chip.boot, chip.stc};
};

/// The channel of the tests.
// uses-cert: stamp GOLD F995-2661-7540-2C36
radio::FmFrequency midChannel()
{
    return *radio_test::fmAt(radio_test::kMidKhz);
}

/// Replies of a tune that works: clear, tune, STC, RSQ command, RSQ.
// uses-cert: stamp GOLD 93A1-02CD-8FA4-E00E
void scriptGoodTune(radio_test::FakeRadioSpi& spi)
{
    spi.addReply(radio_test::kStcPending, 2);
    spi.addReply(radio_test::kStcPending);
    spi.addReply(radio_test::kStcDone);
    spi.addReply(radio_test::kStcPending);
    spi.addReply(radio_test::kRsqReply);
}

/// Replies of the FM_ACF_STATUS that follows the RSQ: CTS, then reply.
// uses-cert: stamp GOLD 694A-7202-365D-35FD
void scriptAcf(radio_test::FakeRadioSpi& spi,
               std::span<const std::uint8_t> reply)
{
    spi.addReply(radio_test::kStcPending);
    spi.addReply(reply);
}

/// True when the signal holds the RSQ reply and no ACF state.
// uses-cert: stamp GOLD 327F-3682-D503-8634
bool rsqWithoutAcf(const std::optional<radio::FmSignal>& signal)
{
    return signal.has_value() && signal->rssi.dbuv == radio_test::kRsqRssi &&
           signal->snr.value() == radio_test::kRsqSnr &&
           !signal->acf.has_value();
}

}  // namespace

/// Clear the old STC, tune, wait, then read and acknowledge, then read
/// the ACF state.
// uses-cert: stamp GOLD DFF5-875F-1EE5-D4BB
TEST(FmTuner, TuneSendsTheCommandsInOrder)
{
    Rig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(midChannel()).has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kRsqClearBytes),
        radio_test::bytesOf(radio_test::kTuneMidBytes),
        radio_test::bytesOf(radio_test::kRsqClearBytes),
        radio_test::bytesOf(radio_test::kAcfStatusBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
}

/// The measure of the tune is what signal() answers.
// uses-cert: stamp GOLD DD0A-058A-1A7B-E6E0
TEST(FmTuner, TuneStoresTheSignal)
{
    Rig rig;
    scriptGoodTune(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.tune(midChannel()).has_value());
    const auto signal = rig.tuner.signal();
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(signal->rssi.dbuv, radio_test::kRsqRssi);
    EXPECT_EQ(signal->snr.value(), radio_test::kRsqSnr);
    EXPECT_EQ(signal->carrier.offset.value(), radio_test::kRsqOffsetPpm);
    EXPECT_EQ(signal->multipath, radio_test::kRsqMultipath);
    EXPECT_EQ(signal->frequency,
              radio_test::kiloHertz(radio_test::kMidKhz));
    EXPECT_EQ(signal->validity, radio::SignalValidity::Valid);
}

/// No STC: Timeout and no measure, not even the one of before.
// uses-cert: stamp GOLD 2C90-2590-D6E9-B407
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
// uses-cert: stamp GOLD 36D7-185B-81EB-5884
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
// uses-cert: stamp GOLD DC3E-B42C-3062-0DD4
TEST(FmTuner, WrongBandUsesNoBus)
{
    Rig rig{radio::BootState::booted(radio::Band::Dab)};
    const auto tuned = rig.tuner.tune(midChannel());
    ASSERT_FALSE(tuned.has_value());
    EXPECT_EQ(tuned.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(rig.chip.spi.transfers().empty());
}

/// ERR_CMD on the tune command.
// uses-cert: stamp GOLD 9B7D-FA56-2D7E-DB31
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
// uses-cert: stamp GOLD 7A39-BAAC-1BE3-D299
TEST(FmTuner, MuteChipIsChipMute)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kSilent);
    const auto result = rig.tuner.tune(midChannel());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::ChipMute);
}

/// refresh() reads again without acknowledging or tuning, RSQ then ACF.
// uses-cert: stamp GOLD 72A1-2F62-62F4-850D
TEST(FmTuner, RefreshReadsWithoutTuning)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kRsqReply);
    ASSERT_TRUE(rig.tuner.refresh().has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kRsqKeepBytes),
        radio_test::bytesOf(radio_test::kAcfStatusBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
    ASSERT_TRUE(rig.tuner.signal().has_value());
    EXPECT_EQ(rig.tuner.signal()->rssi.dbuv, radio_test::kRsqRssi);
}

/// A refresh that fails leaves no stale measure.
// uses-cert: stamp GOLD E2C1-1877-0F07-3432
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

/// The ACF state read after the RSQ is part of the signal.
// uses-cert: stamp GOLD E5CE-BC77-9A88-5293
TEST(FmTuner, TuneReadsTheAcfState)
{
    Rig rig;
    scriptGoodTune(rig.chip.spi);
    scriptAcf(rig.chip.spi, radio_test::kAcfActiveReply);
    ASSERT_TRUE(rig.tuner.tune(midChannel()).has_value());
    const auto signal = rig.tuner.signal();
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(signal->rssi.dbuv, radio_test::kRsqRssi);
    ASSERT_TRUE(signal->acf.has_value());
    EXPECT_EQ(signal->acf->blend.activity, radio::AcfActivity::Active);
    EXPECT_EQ(signal->acf->pilot, radio::StereoPilot::Present);
    EXPECT_EQ(signal->acf->separation.value(),
              radio_test::kActiveSeparationPct);
}

/// A refused or short FM_ACF_STATUS keeps the RSQ and leaves no ACF.
// uses-cert: stamp GOLD F19F-A311-040E-E11B
TEST(FmTuner, BadAcfKeepsTheRsq)
{
    Rig refused;
    Rig cut;
    scriptGoodTune(refused.chip.spi);
    scriptAcf(refused.chip.spi, radio_test::kAcfRefusedReply);
    scriptGoodTune(cut.chip.spi);
    scriptAcf(cut.chip.spi, radio_test::kAcfShortReply);
    ASSERT_TRUE(refused.tuner.tune(midChannel()).has_value());
    ASSERT_TRUE(cut.tuner.tune(midChannel()).has_value());
    EXPECT_TRUE(rsqWithoutAcf(refused.tuner.signal()));
    EXPECT_TRUE(rsqWithoutAcf(cut.tuner.signal()));
}

/// A bus that fails on FM_ACF_STATUS keeps the refresh and the RSQ.
// uses-cert: stamp GOLD 4E9F-07B6-B12D-D3CB
TEST(FmTuner, BusFailureOnAcfKeepsTheRsq)
{
    Rig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kRsqReply);
    rig.chip.spi.breakBus(radio_test::kRsqRefreshTransfers);
    ASSERT_TRUE(rig.tuner.refresh().has_value());
    EXPECT_TRUE(rsqWithoutAcf(rig.tuner.signal()));
}
