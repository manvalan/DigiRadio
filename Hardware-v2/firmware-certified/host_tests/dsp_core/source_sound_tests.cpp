// uses-cert: stamp-file GOLD CFA6-D143-979F-3045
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
// uses-cert: stamp GOLD EC74-EE13-F33E-D0EB
dsp::EqBandSetting band()
{
    return dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
                                    dsp::test::kRefQ, dsp::test::kRefGainDb)
        .value();
}

/// The reference band in the first stage of the profile and in the first
/// free one, a Bluetooth trim of 0 dB, no loudness and no enhancer.
// uses-cert: stamp GOLD 1791-313A-54B7-A675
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
// uses-cert: stamp GOLD 2301-E5FA-E70A-58E1
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

}  // namespace

/// One command writes both groups of bands, the trim, the loudness and the
/// enhancer.
// uses-cert: stamp GOLD 59BE-0B65-4D08-BEE7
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
// uses-cert: stamp GOLD 6F07-CEAE-CAB9-F9EF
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
