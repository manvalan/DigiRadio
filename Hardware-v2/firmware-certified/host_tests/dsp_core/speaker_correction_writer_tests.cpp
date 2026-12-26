// uses-cert: stamp-file GOLD 8636-9DB7-7F17-B5A4
/// @file
/// Host tests of the writer of the corrections of the outputs.

#include <array>

#include <gtest/gtest.h>

#include "chip_scene.hpp"
#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/speaker_correction_writer.hpp"
#include "mix_desk_test_constants.hpp"
#include "mixing_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerOutput;
using dsp::MuteState;

/// A correction with one stage that changes the sound.
// uses-cert: stamp GOLD 832F-5E1E-C9F3-8727
dsp::SpeakerCorrection halved(MixerOutput output)
{
    const std::array stages{
        dsp::BiquadCoeffs::make({kMixStageB0, 0, 0, 0, 0}).value()};
    return dsp::SpeakerCorrection::make(output, stages).value();
}

/// The writer over the fake chip.
// uses-cert: stamp GOLD 65BA-8D33-3E0A-AACA
struct CorrectionBench {
    StripChip chip;
    SilentSpeaker speaker;
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
    dsp::mixer::SpeakerCorrectionWriter writer{
        {chip.safeload, chip.bus, outputs}};

    /// The word of the mute of the optical output.
    // uses-cert: stamp GOLD 184E-01D4-3B95-B6F8
    std::int32_t toslinkMute()
    {
        return dsp::readCellWord(chip.bus,
            dsp::mixer::kOutputMuteCellsV6[1].left).value();
    }

    /// The word of b0 of the first stage of the optical output.
    // uses-cert: stamp GOLD 4E07-7A0F-293C-CB4C
    std::int32_t firstB0()
    {
        return dsp::readCellWord(chip.bus, static_cast<std::uint16_t>(
            dsp::v6::kOutEqToslinkBase[0] + dsp::v6::kEqSlotB0)).value();
    }
};

}  // namespace

// uses-cert: stamp GOLD C6DE-C8AF-248F-13A0
TEST(SpeakerCorrectionWriter, LoadsTheStagesUnderTheMuteAndLiftsIt)
{
    CorrectionBench bench;
    const auto correction = halved(MixerOutput::Toslink);
    ASSERT_TRUE(bench.writer.load(correction, MuteState::Passing));
    const auto words = correction.stage(
        *dsp::CorrectionStageIndex::make(0))->words();
    EXPECT_EQ(bench.firstB0(), words[dsp::v6::kEqSlotB0]);
    EXPECT_EQ(bench.toslinkMute(), dsp::kMuteOpen);
}

// uses-cert: stamp GOLD B346-F628-BFBD-837D
TEST(SpeakerCorrectionWriter, AMutedOutputStaysMuted)
{
    CorrectionBench bench;
    ASSERT_TRUE(bench.writer.load(
        halved(MixerOutput::Toslink), MuteState::Muted));
    EXPECT_EQ(bench.toslinkMute(), dsp::kMuteClosed);
}

// uses-cert: stamp GOLD 7DC8-9A53-00DD-249F
TEST(SpeakerCorrectionWriter, AStageThatDoesNotReadBackLeavesTheMuteClosed)
{
    CorrectionBench bench;
    bench.chip.bus.corrupt(dsp::v6::kOutEqToslinkBase[1]);
    const auto done = bench.writer.load(
        halved(MixerOutput::Toslink), MuteState::Passing);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::ReadbackMismatch);
    EXPECT_EQ(bench.toslinkMute(), dsp::kMuteClosed);
}
