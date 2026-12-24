// uses-cert: stamp-file GOLD 2D8E-D82A-2FE9-B6E9
/// @file
/// Host tests of the one command that writes the sound of a source.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "dsp/audio_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// The reference band.
// uses-cert: stamp GOLD 0F9B-A121-3057-3B4F
dsp::EqBandSetting band()
{
    return dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
                                    dsp::test::kRefQ, dsp::test::kRefGainDb)
        .value();
}

/// The reference band in the first stage of the profile and in the first
/// free one, a Bluetooth trim of 0 dB, no loudness and no enhancer.
// uses-cert: stamp GOLD A4B9-70A1-6015-503E
dsp::ApplySourceSound sourceSound()
{
    dsp::EqBands eq;
    eq.profile.stages.front() = band();
    eq.free.stages.front() = band();
    return {eq,
            {dsp::TrimInput::Bluetooth, dsp::TrimGain::make(0).value()},
            {dsp::LoudnessMode::Off},
            {dsp::BassEnhancerMode::Off,
             dsp::BassIntensity::make(0).value()}};
}

/// The word the chip holds in a cell.
// uses-cert: stamp GOLD A146-AAC2-84D0-69ED
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

}  // namespace

/// One command writes both groups of bands, the trim, the loudness and the
/// enhancer.
// uses-cert: stamp GOLD 7C83-04CB-306B-8325
TEST(SourceSound, WritesTheWholeSoundInOneCommand)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(sourceSound()));
    EXPECT_EQ(held(bench,
                   dsp::test::kEqBases.at(dsp::test::kFirstProfileStage)),
              dsp::test::kRefWords.front());
    EXPECT_EQ(held(bench,
                   dsp::test::kEqBases.at(dsp::test::kFirstFreeBandStage)),
              dsp::test::kRefWords.front());
    EXPECT_EQ(held(bench, dsp::test::kTrimBtLeftCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(held(bench, dsp::test::kLoudnessCell), dsp::kLoudnessFlat);
    EXPECT_EQ(held(bench, dsp::test::kEnhancerSwitchCell), 0);
}

/// A band that does not read back ends the command before the trim.
// uses-cert: stamp GOLD D312-DB42-52AF-5AFC
TEST(SourceSound, AFailedBandWritesNoTrim)
{
    TaskBench bench;
    bench.board.bus.corrupt(
        dsp::test::kEqBases.at(dsp::test::kFirstFreeBandStage));
    const auto done = bench.served(sourceSound());
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::ReadbackMismatch);
    EXPECT_EQ(held(bench, dsp::test::kTrimBtLeftCell), 0);
    EXPECT_FALSE(bench.sound.features.desired()
                     .eq.at(dsp::test::kFirstProfileStage));
}
