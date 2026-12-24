// uses-cert: stamp-file GOLD 0E92-EEE8-2A08-A1A1
/// @file
/// Host tests of the trim that moves in small steps.

#include <gtest/gtest.h>

#include "dsp/cell_read.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/trim_glide.hpp"
#include "fakes.hpp"
#include "trim_glide_test_constants.hpp"

namespace {

using dsp::TrimPermit;

/// A gate the test opens and closes.
// uses-cert: stamp GOLD 0585-E087-76E6-EAFC
class FakeTrimGate : public dsp::ITrimGate {
public:
    /// Says from now on what may be done.
    // uses-cert: stamp GOLD 308E-6C23-BA53-6F93
    void say(TrimPermit permit) { permit_ = permit; }

    /// What the test last said.
    // uses-cert: stamp GOLD 5930-F9F5-D878-55D3
    [[nodiscard]] TrimPermit permit() const override { return permit_; }

private:
    TrimPermit permit_ = TrimPermit::Write;
};

/// The gain of so many dB.
// uses-cert: stamp GOLD 8CAF-8204-371B-CBA9
dsp::TrimGain gain(double decibels)
{
    return dsp::TrimGain::make(decibels).value();
}

/// A glide of the radio trim over a fake chip.
// uses-cert: stamp GOLD B0D4-7DC3-3352-5B27
struct GlideBench {
    // uses-cert: stamp GOLD DF99-859A-7906-BECE
    explicit GlideBench(double heldDb = 0)
        : glide({trims, gate}, {dsp::TrimInput::Radio, gain(heldDb)}) {}

    /// One step; the gain the left and the right cell then hold must agree.
    // uses-cert: stamp GOLD 13F9-A1CE-F0B4-F138
    std::int32_t stepped()
    {
        EXPECT_TRUE(glide.step());
        const auto left =
            dsp::readCellWord(bus, dsp::test::kRadioTrimLeftCell).value();
        EXPECT_EQ(
            dsp::readCellWord(bus, dsp::test::kRadioTrimRightCell).value(),
            left);
        return left;
    }

    dsp::fakes::CallLog log;
    dsp::fakes::FakeAdauBus bus{log};
    dsp::fakes::FakeDelay delay{log};
    dsp::SafeloadWriter writer{bus, delay};
    dsp::SourceTrims trims{writer};
    FakeTrimGate gate;
    dsp::TrimGlide glide;
};

/// The word of a gain.
// uses-cert: stamp GOLD F932-1E85-0C1E-F93B
std::int32_t word(double decibels)
{
    return dsp::gainDbToFixed824(decibels).value();
}

}  // namespace

/// Nothing is written while there is nowhere to go.
// uses-cert: stamp GOLD 6667-B856-57F2-1153
TEST(TrimGlide, StartsIdle)
{
    GlideBench bench;
    EXPECT_TRUE(bench.glide.idle());
    EXPECT_TRUE(bench.glide.step());
    EXPECT_TRUE(bench.bus.writes().empty());
}

/// Steps of one dB and an exact arrival.
// uses-cert: stamp GOLD A048-0186-8A83-3E6F
TEST(TrimGlide, MovesByStepsAndArrives)
{
    GlideBench bench;
    bench.glide.aim(gain(dsp::test::kGlideEndDb));
    for (const double expected : dsp::test::kGlideCourseDb) {
        EXPECT_FALSE(bench.glide.idle());
        EXPECT_EQ(bench.stepped(), word(expected));
    }
    EXPECT_TRUE(bench.glide.idle());
    EXPECT_DOUBLE_EQ(bench.glide.gain().decibels(), dsp::test::kGlideEndDb);
}

/// A rounding residue does not cost a step.
// uses-cert: stamp GOLD FB0F-62CA-6D95-49C5
TEST(TrimGlide, OneStepWhenTheEndIsOneStepAway)
{
    GlideBench bench(dsp::test::kUnevenStartDb);
    bench.glide.aim(gain(dsp::test::kUnevenEndDb));
    EXPECT_EQ(bench.stepped(), word(dsp::test::kUnevenEndDb));
    EXPECT_TRUE(bench.glide.idle());
}

/// A new target is approached from where the glide is.
// uses-cert: stamp GOLD 6B8C-98AE-E418-433C
TEST(TrimGlide, TurnsFromTheCurrentGain)
{
    GlideBench bench;
    bench.glide.aim(gain(dsp::test::kGlideFarDb));
    static_cast<void>(bench.stepped());
    bench.glide.aim(gain(dsp::test::kGlideTurnDb));
    for (const double expected : dsp::test::kGlideBackDb) {
        EXPECT_EQ(bench.stepped(), word(expected));
    }
    EXPECT_TRUE(bench.glide.idle());
}

/// A bus error is reported and ends the course.
// uses-cert: stamp GOLD 9980-4510-8C47-5AA5
TEST(TrimGlide, StopsOnABusError)
{
    GlideBench bench;
    bench.bus.failOnCall(1);
    bench.glide.aim(gain(dsp::test::kGlideFarDb));
    const auto failed = bench.glide.step();
    ASSERT_FALSE(failed);
    EXPECT_EQ(failed.error(), dsp::DspError::Spi);
    EXPECT_TRUE(bench.glide.idle());
    EXPECT_DOUBLE_EQ(bench.glide.gain().decibels(), 0);
    const auto written = bench.bus.writes().size();
    EXPECT_TRUE(bench.glide.step());
    EXPECT_EQ(bench.bus.writes().size(), written);
}

/// While the chip is being changed nothing is written; then it goes on.
// uses-cert: stamp GOLD 8938-FFF0-7E16-F159
TEST(TrimGlide, WaitsWhileTheGateSaysSo)
{
    GlideBench bench;
    bench.glide.aim(gain(dsp::test::kGlideFarDb));
    static_cast<void>(bench.stepped());
    const auto written = bench.bus.writes().size();
    bench.gate.say(TrimPermit::Wait);
    EXPECT_TRUE(bench.glide.step());
    EXPECT_TRUE(bench.glide.step());
    EXPECT_EQ(bench.bus.writes().size(), written);
    EXPECT_FALSE(bench.glide.idle());
    bench.gate.say(TrimPermit::Write);
    EXPECT_EQ(bench.stepped(), word(dsp::test::kGlideCourseDb[1]));
}

/// A trim written by someone else ends the course and is the new start.
// uses-cert: stamp GOLD E62A-F23B-CE0F-525E
TEST(TrimGlide, TakesOverAGainWrittenElsewhere)
{
    GlideBench bench;
    bench.glide.aim(gain(dsp::test::kGlideFarDb));
    bench.glide.assume(gain(dsp::test::kGlideTurnDb));
    EXPECT_TRUE(bench.glide.idle());
    EXPECT_TRUE(bench.glide.step());
    EXPECT_TRUE(bench.bus.writes().empty());
    bench.glide.aim(gain(dsp::test::kGlideEndDb));
    EXPECT_EQ(bench.stepped(), word(dsp::test::kGlideBackDb.front()));
}
