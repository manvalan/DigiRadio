// uses-cert: stamp-file GOLD 8C18-CFFE-5114-903F
/// @file
/// Host tests of the correction of an output.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "correction_test_constants.hpp"
#include "dsp/speaker_correction.hpp"

namespace {

using dsp::BiquadCoeffs;
using dsp::CorrectionError;
using dsp::MixerOutput;
using dsp::SpeakerCorrection;

constexpr std::array kLineOutputs{MixerOutput::Toslink, MixerOutput::Esp32};
constexpr std::array kOutputs{MixerOutput::BtSpeaker, MixerOutput::Toslink,
                              MixerOutput::Esp32};

/// A stage that is not the pass-through.
// uses-cert: stamp GOLD B711-BC21-D27A-29A0
BiquadCoeffs halved()
{
    return BiquadCoeffs::make({dsp::test::kHalfGain, 0, 0, 0, 0}).value();
}

/// That many of those stages.
// uses-cert: stamp GOLD DFFB-44E6-75C6-D349
std::vector<BiquadCoeffs> halves(std::size_t count)
{
    return std::vector<BiquadCoeffs>(count, halved());
}

/// The index of a stage.
// uses-cert: stamp GOLD 6EDD-9AD4-9691-7853
dsp::CorrectionStageIndex at(std::size_t index)
{
    return dsp::CorrectionStageIndex::make(static_cast<std::uint8_t>(index))
        .value();
}

/// Checks that the stages from one place to the count are all that one.
// uses-cert: stamp GOLD 0A7E-8F95-58F9-CC3C
void expectStages(const SpeakerCorrection& correction, std::size_t from,
                  std::size_t to, const BiquadCoeffs& words)
{
    for (std::size_t index = from; index < to; ++index) {
        const auto stage = correction.stage(at(index));
        ASSERT_TRUE(stage) << index;
        EXPECT_EQ(*stage, words) << index;
    }
}

}  // namespace

/// The speaker has eight stages, each other output four.
// uses-cert: stamp GOLD 0FEA-7C77-5C0A-F63B
TEST(SpeakerCorrection, StagesDependOnTheOutput)
{
    EXPECT_EQ(dsp::correctionStages(MixerOutput::BtSpeaker).value(),
              dsp::test::kSpeakerStages);
    for (const auto output : kLineOutputs) {
        EXPECT_EQ(dsp::correctionStages(output).value(),
                  dsp::test::kLineStages);
    }
}

/// The factory correction passes through in every stage of its output.
// uses-cert: stamp GOLD 800D-E037-8AD3-1DF8
TEST(SpeakerCorrection, FlatPassesThrough)
{
    for (const auto output : kOutputs) {
        const auto flat = SpeakerCorrection::flat(output);
        EXPECT_EQ(flat.output(), output);
        EXPECT_EQ(flat.stageCount(), dsp::correctionStages(output));
        expectStages(flat, 0, flat.stageCount().value(),
                     BiquadCoeffs::passThrough());
    }
}

/// The stages not given pass through.
// uses-cert: stamp GOLD ACE7-92ED-21E5-FED9
TEST(SpeakerCorrection, PadsWithPassThrough)
{
    const auto made = SpeakerCorrection::make(
        MixerOutput::Toslink, halves(dsp::test::kSomeStages));
    ASSERT_TRUE(made);
    expectStages(*made, 0, dsp::test::kSomeStages, halved());
    expectStages(*made, dsp::test::kSomeStages, dsp::test::kLineStages,
                 BiquadCoeffs::passThrough());
}

/// An output takes as many stages as it has, and no more.
// uses-cert: stamp GOLD A1FB-BB36-0D75-9A04
TEST(SpeakerCorrection, RefusesTooManyStages)
{
    for (const auto output : kOutputs) {
        const std::size_t count = dsp::correctionStages(output).value();
        const auto full = SpeakerCorrection::make(output, halves(count));
        ASSERT_TRUE(full);
        expectStages(*full, 0, count, halved());
        const auto over =
            SpeakerCorrection::make(output, halves(count + 1));
        ASSERT_FALSE(over);
        EXPECT_EQ(over.error(), CorrectionError::TooManyStages);
    }
}

/// Beyond the count of its output there is no stage.
// uses-cert: stamp GOLD B1A0-B714-A163-48DB
TEST(SpeakerCorrection, HasNoStageBeyondTheCount)
{
    for (const auto output : kLineOutputs) {
        const auto stage = SpeakerCorrection::flat(output).stage(
            at(dsp::test::kLineStages));
        ASSERT_FALSE(stage);
        EXPECT_EQ(stage.error(), CorrectionError::NoSuchStage);
    }
}

/// Equal when the output and every stage are.
// uses-cert: stamp GOLD 5AE6-A5FD-E687-DD0E
TEST(SpeakerCorrection, ComparesByOutputAndStages)
{
    const auto flat = SpeakerCorrection::flat(MixerOutput::Toslink);
    EXPECT_EQ(SpeakerCorrection::make(MixerOutput::Toslink, {}).value(),
              flat);
    EXPECT_NE(SpeakerCorrection::flat(MixerOutput::Esp32), flat);
    EXPECT_NE(SpeakerCorrection::make(MixerOutput::Toslink, halves(1))
                  .value(),
              flat);
}
