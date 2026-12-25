// uses-cert: stamp-file GOLD 34B0-A597-C069-4C35
/// @file
/// Host tests of the one command that writes the sound of a source.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "desk_test_constants.hpp"
#include "sounding_bank.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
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
/// free one, a radio level under 0 dB and no loudness.
// uses-cert: stamp GOLD EE88-0AAB-45FA-663E
dsp::ApplySourceSound sourceSound()
{
    dsp::EqBands eq;
    eq.profile.stages.front() = band();
    eq.free.stages.front() = band();
    return {eq,
            {dsp::TrimInput::Radio,
             dsp::TrimGain::make(dsp::test::kDeskTrimDb).value()},
            {dsp::LoudnessMode::Off}};
}

/// The word the chip holds in a cell.
// uses-cert: stamp GOLD A146-AAC2-84D0-69ED
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

}  // namespace

/// One command writes both groups of bands, the trim and the loudness.
// uses-cert: stamp GOLD 5CA6-0DF1-B679-81A3
TEST(SourceSound, WritesTheWholeSoundInOneCommand)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(sourceSound()));
    const auto& banks = bench.sound.banks;
    EXPECT_EQ(held(bench, dsp::test::soundingBase(
                              banks, dsp::test::kFirstProfileStage)),
              dsp::test::kRefWords.front());
    EXPECT_EQ(held(bench, dsp::test::soundingBase(
                              banks, dsp::test::kFirstFreeBandStage)),
              dsp::test::kRefWords.front());
    EXPECT_EQ(held(bench, dsp::test::kInputRadioLeftCell),
              dsp::test::kWordDeskTrim);
    EXPECT_EQ(held(bench, dsp::test::kLoudnessCellV6), dsp::kLoudnessFlat);
}

/// A band that does not read back ends the command before the trim.
// uses-cert: stamp GOLD D1EE-8E70-F0D3-CB92
TEST(SourceSound, AFailedBandWritesNoTrim)
{
    TaskBench bench;
    bench.board.bus.corrupt(
        dsp::v6::kEqBBase.at(dsp::test::kFirstFreeBandStage));
    const auto done = bench.served(sourceSound());
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::ReadbackMismatch);
    EXPECT_EQ(held(bench, dsp::test::kInputRadioLeftCell),
              dsp::test::kUnityCell);
    EXPECT_FALSE(bench.sound.features.desired()
                     .eq.at(dsp::test::kFirstProfileStage));
}
