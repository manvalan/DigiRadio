// uses-cert: stamp-file GOLD CD81-C9BE-8050-0306
/// @file
/// Host tests of what a glide of strip gains tells when it fails.

#include <gtest/gtest.h>

#include <array>

#include "dsp/gain_glide.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::mixer::GainLane;

/// The cells of the radio input.
constexpr dsp::StereoCells kRadio = dsp::mixer::kInputVolumeCells.front();

/// The radio input on its way between two gains.
// uses-cert: stamp GOLD CA70-25C9-E836-1191
GainLane radioLane(
    core::Level<core::ddB> from, core::Level<core::ddB> to)
{
    return {kRadio, stripGain(from), stripGain(to)};
}

/// A glide of one lane over a fresh chip, with one transfer that fails.
// uses-cert: stamp GOLD F0F3-69D8-41B2-0E40
struct FailedGlide {
    // uses-cert: stamp GOLD 424E-C667-ADC9-6B6D
    FailedGlide(const GainLane& lane, std::size_t transfer)
    {
        chip.bus.failOnCall(transfer);
        std::array lanes{lane};
        done = glide.run(lanes);
    }

    /// The word of the gain it tells it reached.
    // uses-cert: stamp GOLD B63B-1465-F567-698F
    [[nodiscard]] std::int32_t reachedWord() const
    {
        return wordAt(done.error().reached.lastWritten.value());
    }

    StripChip chip;
    dsp::mixer::GainGlide glide{chip.safeload, chip.delay};
    std::expected<void, dsp::mixer::GlideFailure> done{};
};

/// Fails the left cell at that step, and checks the gain told.
// uses-cert: stamp GOLD BD51-155A-18A7-993F
void expectTheStepBefore(core::Level<core::ddB> from,
    core::Level<core::ddB> to, std::size_t step)
{
    const FailedGlide failed{radioLane(from, to),
        (step - 1) * kBusWritesOnePairStep + kBusWritesOneCell};
    ASSERT_FALSE(failed.done);
    EXPECT_EQ(failed.done.error().cause, dsp::DspError::Spi);
    const auto words = wordsOf(failed.chip.bus, kRadio.left);
    ASSERT_EQ(words.size(), step);
    EXPECT_EQ(failed.reachedWord(),
        step == 1 ? wordAt(from) : words[step - 2]);
}

}  // namespace

// uses-cert: stamp GOLD 0A6E-D92C-FD6F-6B97
TEST(GainGlide, AFailedGlideTellsTheLastGainWritten)
{
    for (const std::size_t step :
        {std::size_t{1}, kGlideMiddleStep, kStepsClosedToUnity}) {
        SCOPED_TRACE(step);
        expectTheStepBefore(kStripUnity, kStripClosed, step);
        expectTheStepBefore(kStripClosed, kStripUnity, step);
    }
}

// uses-cert: stamp GOLD AA47-C80C-6D1D-74E9
TEST(GainGlide, AStepWrittenOnOneCellOnlyIsNotToldAsReached)
{
    const FailedGlide failed{radioLane(kStripUnity, kStripClosed),
        kGlideMiddleStep * kBusWritesOnePairStep};
    ASSERT_FALSE(failed.done);
    const auto left = wordsOf(failed.chip.bus, kRadio.left);
    ASSERT_EQ(left.size(), kGlideMiddleStep);
    EXPECT_EQ(failed.reachedWord(), left[kGlideMiddleStep - 2]);
}
