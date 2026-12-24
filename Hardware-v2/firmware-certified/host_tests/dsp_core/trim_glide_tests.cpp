// uses-cert: stamp-file GOLD 3ED3-12FC-164E-0BAF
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
// uses-cert: stamp GOLD 576D-575A-ECB1-02D1
class FakeTrimGate : public dsp::ITrimGate {
public:
    /// Says from now on what may be done.
    // uses-cert: stamp GOLD F66E-4802-1864-5BA7
    void say(TrimPermit permit) { permit_ = permit; }

    /// What the test last said.
    // uses-cert: stamp GOLD 90D9-0443-794B-F212
    [[nodiscard]] TrimPermit permit() const override { return permit_; }

private:
    TrimPermit permit_ = TrimPermit::Write;
};

/// The gain of so many dB.
// uses-cert: stamp GOLD 6F97-4FFC-179B-55C7
dsp::TrimGain gain(double decibels)
{
    return dsp::TrimGain::make(decibels).value();
}

/// A glide of the radio trim over a fake chip.
// uses-cert: stamp GOLD C9CE-8502-5D56-1401
struct GlideBench {
    // uses-cert: stamp GOLD 55FB-7F9D-C9A3-AD10
    explicit GlideBench(double heldDb = 0)
        : glide({trims, gate}, {dsp::TrimInput::Radio, gain(heldDb)}) {}

    /// One step; the gain the left and the right cell then hold must agree.
    // uses-cert: stamp GOLD 5277-B84A-9A2E-1F7A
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
// uses-cert: stamp GOLD 704E-7D03-1AEE-05C7
std::int32_t word(double decibels)
{
    return dsp::gainDbToFixed824(decibels).value();
}

}  // namespace

/// Nothing is written while there is nowhere to go.
// uses-cert: stamp GOLD 20AE-4331-112F-17E2
TEST(TrimGlide, StartsIdle)
{
    GlideBench bench;
    EXPECT_TRUE(bench.glide.idle());
    EXPECT_TRUE(bench.glide.step());
    EXPECT_TRUE(bench.bus.writes().empty());
}

/// Steps of one dB and an exact arrival.
// uses-cert: stamp GOLD BA6E-BBAB-539E-AEF9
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
// uses-cert: stamp GOLD F744-8495-9C16-C2AC
TEST(TrimGlide, OneStepWhenTheEndIsOneStepAway)
{
    GlideBench bench(dsp::test::kUnevenStartDb);
    bench.glide.aim(gain(dsp::test::kUnevenEndDb));
    EXPECT_EQ(bench.stepped(), word(dsp::test::kUnevenEndDb));
    EXPECT_TRUE(bench.glide.idle());
}

/// A new target is approached from where the glide is.
// uses-cert: stamp GOLD A3BF-C16A-1A4D-898F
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
// uses-cert: stamp GOLD 2479-7F7F-9949-0E47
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
// uses-cert: stamp GOLD 5EC1-08FF-B79C-9BA2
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
// uses-cert: stamp GOLD BBB0-79E7-D974-5427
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
