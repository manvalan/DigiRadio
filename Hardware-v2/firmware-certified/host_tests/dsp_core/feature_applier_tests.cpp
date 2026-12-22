// uses-cert: stamp-file GOLD C7E6-2B46-0F1C-945F
/// @file
/// Host tests of the applier of the wanted sound: what is written, what is
/// remembered and what a failure leaves behind.

#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/cell_read.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "fakes.hpp"

namespace {

/// The fake chip.
// uses-cert: stamp GOLD BBFC-7B9D-29CF-8327
struct Chip {
    /// Shared call log.
    dsp::fakes::CallLog log;
    /// Recording bus.
    dsp::fakes::FakeAdauBus bus{log};
    /// Recording delay.
    dsp::fakes::FakeDelay delay{log};
    /// Core that runs until stopped.
    dsp::fakes::FakeCoreProbe probe;
};

/// The applier on the fake chip.
// uses-cert: stamp GOLD BC4A-9AD7-DEBE-F878
struct Bench : Chip {
    /// Safeload over the bus.
    dsp::SafeloadWriter safeload{bus, delay};
    /// Loads the stages.
    dsp::VerifiedStageWriter stages{safeload, bus, probe};
    /// EQ of the program.
    dsp::EqWriter eq{stages};
    /// Applier under test.
    dsp::FeatureApplier applier{eq};
};

/// The five profile bands with the reference band in the first two.
// uses-cert: stamp GOLD 71AE-A0B7-700C-3DE1
dsp::ProfileBands twoBands()
{
    const auto band = dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
                                               dsp::test::kRefQ,
                                               dsp::test::kRefGainDb)
                          .value();
    dsp::ProfileBands bands;
    bands.stages.at(0) = band;
    bands.stages.at(1) = band;
    return bands;
}

/// The words the stage with this index holds on the chip.
// uses-cert: stamp GOLD D158-4917-835B-EB44
std::vector<std::int32_t> held(Bench& bench, std::size_t index)
{
    std::vector<std::int32_t> words;
    std::uint16_t cell = dsp::test::kEqBases.at(index);
    for (std::size_t slot = 0; slot < dsp::kEqCoefficientCount; ++slot) {
        words.push_back(dsp::readCellWord(bench.bus, cell++).value());
    }
    return words;
}

/// The words of the reference band.
// uses-cert: stamp GOLD 7A98-706D-93E3-89A9
std::vector<std::int32_t> reference()
{
    return {dsp::test::kRefWords.begin(), dsp::test::kRefWords.end()};
}

/// The shipped words of a stage.
// uses-cert: stamp GOLD 055D-4D70-38B3-5D6F
std::vector<std::int32_t> shipped(std::size_t index)
{
    std::vector<std::int32_t> words;
    for (const std::uint32_t word : dsp::test::kEqShipped.at(index)) {
        words.push_back(static_cast<std::int32_t>(word));
    }
    return words;
}

}  // namespace

/// The changed stages are written, the others left alone, and the change is
/// remembered.
// uses-cert: stamp GOLD AE2C-6A5F-CE91-3248
TEST(FeatureApplier, WritesOnlyTheStagesThatChange)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    EXPECT_EQ(bench.bus.writes().size(),
              2 * dsp::test::kEqWrites);
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage), reference());
    EXPECT_EQ(held(bench, dsp::test::kSecondProfileStage), reference());
    EXPECT_EQ(bench.applier.desired().eq.at(dsp::test::kFirstProfileStage),
              twoBands().stages.at(0));
    const auto writes = bench.bus.writes().size();
    ASSERT_TRUE(bench.applier.change(twoBands()));
    EXPECT_EQ(bench.bus.writes().size(), writes);
}

/// A failure halfway leaves the wanted sound as it was, on the chip too.
// uses-cert: stamp GOLD 419D-1F2B-37B8-1902
TEST(FeatureApplier, AFailureHalfwayPutsBackWhatWasThere)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kCallInSecondStage);
    const auto done = bench.applier.change(twoBands());
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_FALSE(
        bench.applier.desired().eq.at(dsp::test::kFirstProfileStage));
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage),
              shipped(dsp::test::kFirstProfileStage));
    EXPECT_EQ(held(bench, dsp::test::kSecondProfileStage),
              shipped(dsp::test::kSecondProfileStage));
}

/// What could not be put back is written again by the next reapply.
// uses-cert: stamp GOLD 0016-779E-E2BF-FC88
TEST(FeatureApplier, ReapplyFinishesAnInterruptedRepair)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    bench.probe.stop();
    EXPECT_FALSE(bench.applier.change(dsp::ProfileBands{}));
    bench.probe.start();
    const auto before = bench.bus.writes().size();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.bus.writes().size(), before + dsp::test::kEqWrites);
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage), reference());
    const auto writes = bench.bus.writes().size();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.bus.writes().size(), writes);
}

/// After the chip lost its program, the custom stages are written again and
/// only those.
// uses-cert: stamp GOLD 940E-8568-FE83-ED57
TEST(FeatureApplier, ReapplyAfterInvalidateRestoresTheWantedStages)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    const auto writes = bench.bus.writes().size();
    bench.applier.invalidate();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.bus.writes().size(), writes + writes);
}

/// A freshly downloaded chip with nothing wanted gets no write.
// uses-cert: stamp GOLD CB79-54B6-0AD5-E512
TEST(FeatureApplier, InvalidateWritesNothingForTheShippedSound)
{
    Bench bench;
    bench.applier.invalidate();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_TRUE(bench.log.empty());
}

/// Stages 6 to 9 take any band of the EQ, leave the profile alone and go back
/// to the identity they ship with.
// uses-cert: stamp GOLD 7F98-8CCB-6CBE-39AC
TEST(FeatureApplier, SetsAndRestoresTheFreeBands)
{
    Bench bench;
    ASSERT_TRUE(bench.applier.change(twoBands()));
    dsp::FreeBands bands;
    bands.stages.fill(twoBands().stages.front());
    ASSERT_TRUE(bench.applier.change(bands));
    for (std::size_t stage = dsp::test::kFirstFreeBandStage;
         stage < dsp::test::kEqStages; ++stage) {
        EXPECT_EQ(held(bench, stage), reference()) << stage;
    }
    ASSERT_TRUE(bench.applier.change(dsp::FreeBands{}));
    for (std::size_t stage = dsp::test::kFirstFreeBandStage;
         stage < dsp::test::kEqStages; ++stage) {
        EXPECT_EQ(held(bench, stage),
                  std::vector<std::int32_t>(dsp::test::kIdentityWords.begin(),
                                            dsp::test::kIdentityWords.end()))
            << stage;
    }
    EXPECT_EQ(held(bench, dsp::test::kFirstProfileStage), reference());
}
