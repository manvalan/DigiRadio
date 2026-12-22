// uses-cert: stamp-file GOLD CCE2-18D8-C1C6-CBA3
/// @file
/// Host tests of the EQ writer: one safeload per band, locked stage, restore.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "dsp/eq_writer.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"
#include "safeload_log.hpp"

namespace {

/// The writer on fake ports.
// uses-cert: stamp GOLD 77E6-7286-E847-2AC5
struct Bench {
    /// Shared call log.
    dsp::fakes::CallLog log;
    /// Recording bus.
    dsp::fakes::FakeAdauBus bus{log};
    /// Recording delay.
    dsp::fakes::FakeDelay delay{log};
    /// Core that runs until stopped.
    dsp::fakes::FakeCoreProbe probe;
    /// Safeload over the bus.
    dsp::SafeloadWriter safeload{bus, delay};
    /// Loads the stages.
    dsp::VerifiedStageWriter stages{safeload, bus, probe};
    /// Writer under test.
    dsp::EqWriter writer{stages};
};

/// The reference band of the test constants.
// uses-cert: stamp GOLD 7B44-C14C-0890-3747
dsp::EqBandSetting referenceBand()
{
    return dsp::EqBandSetting::make(dsp::test::kRefCenterHz, dsp::test::kRefQ,
                                    dsp::test::kRefGainDb)
        .value();
}

/// The stage with this index.
// uses-cert: stamp GOLD D89C-D948-EC3F-C111
dsp::EqStage stage(std::size_t index)
{
    return dsp::EqStage::make(index).value();
}

/// Checks that the bus saw exactly one safeload of five words at the base.
// uses-cert: stamp GOLD 66B0-087E-297E-0132
void expectOneSafeload(const Bench& bench, std::uint16_t base,
                       const std::vector<std::int32_t>& words)
{
    const auto& writes = bench.bus.writes();
    ASSERT_EQ(writes.size(), dsp::test::kEqWrites);
    for (std::size_t slot = 0; slot < words.size(); ++slot) {
        EXPECT_EQ(writes[slot].address,
                  dsp::test::kSafeloadDataAddress + slot);
        EXPECT_EQ(dsp::test::busWord(writes[slot]), words[slot]) << slot;
    }
    EXPECT_EQ(dsp::test::busWord(writes[dsp::test::kTargetWrite]), base);
    EXPECT_EQ(writes[dsp::test::kCountWrite].address,
              dsp::test::kSafeloadCountAddress);
    EXPECT_EQ(dsp::test::busWord(writes[dsp::test::kCountWrite]),
              dsp::test::kEqWordCount);
}

/// The shipped words of a stage as the bus carries them.
// uses-cert: stamp GOLD 8980-5456-E0C7-1E6F
std::vector<std::int32_t> shipped(std::size_t index)
{
    std::vector<std::int32_t> words;
    for (const std::uint32_t word : dsp::test::kEqShipped[index]) {
        words.push_back(static_cast<std::int32_t>(word));
    }
    return words;
}

}  // namespace

/// One five-word safeload at the stage base, words in memory order.
// uses-cert: stamp GOLD A3CE-17AF-131C-BCBB
TEST(EqWriter, SetBandIsOneSafeloadInMemoryOrder)
{
    Bench bench;
    ASSERT_TRUE(bench.writer.setBand(stage(dsp::test::kFreeStage),
                                     referenceBand()));
    expectOneSafeload(
        bench, dsp::test::kEqBases[dsp::test::kFreeStage],
        {dsp::test::kRefWords.begin(), dsp::test::kRefWords.end()});
}

/// A band at 0 dB is the filter the program ships with, so that an equalizer
/// with every gain at zero sounds like the program.
// uses-cert: stamp GOLD 4D7D-9057-E380-CB03
TEST(EqWriter, FlatBandWritesTheShippedWords)
{
    Bench bench;
    const auto flat = dsp::EqBandSetting::make(
        dsp::test::kRefCenterHz, dsp::test::kRefQ, 0);
    ASSERT_TRUE(flat);
    ASSERT_TRUE(bench.writer.setBand(stage(dsp::test::kFreeStage), *flat));
    expectOneSafeload(bench, dsp::test::kEqBases[dsp::test::kFreeStage],
                      shipped(dsp::test::kFreeStage));
}

/// A flat band of a stage shipped flat is written as the identity.
// uses-cert: stamp GOLD 80F8-C5F5-3D8D-5944
TEST(EqWriter, FlatBandOfAFreeStageWritesTheIdentity)
{
    Bench bench;
    const auto flat = dsp::EqBandSetting::make(
        dsp::test::kRefCenterHz, dsp::test::kRefQ, 0);
    ASSERT_TRUE(flat);
    ASSERT_TRUE(bench.writer.setBand(stage(dsp::test::kLastStage), *flat));
    expectOneSafeload(
        bench, dsp::test::kEqBases[dsp::test::kLastStage],
        {dsp::test::kIdentityWords.begin(), dsp::test::kIdentityWords.end()});
}

/// The 20 Hz high-pass cannot be replaced.
// uses-cert: stamp GOLD E612-D7CF-80A7-5470
TEST(EqWriter, StageZeroIsLocked)
{
    Bench bench;
    const auto done = bench.writer.setBand(stage(dsp::test::kLockedStage),
                                           referenceBand());
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::BadArgument);
    EXPECT_TRUE(bench.log.empty());
}

/// Restoring writes exactly the export defaults, stage 0 included. The even
/// stages lie in DM0 and the odd ones in DM1: both use one count register.
// uses-cert: stamp GOLD 01DF-00B3-0617-518C
TEST(EqWriter, RestoreWritesTheShippedWords)
{
    for (std::size_t index = 0; index < dsp::test::kEqStages; ++index) {
        Bench bench;
        ASSERT_TRUE(bench.writer.restoreBand(stage(index))) << index;
        expectOneSafeload(bench, dsp::test::kEqBases[index], shipped(index));
    }
}

/// With the core stopped nothing touches the bus.
// uses-cert: stamp GOLD B934-BD76-940E-A355
TEST(EqWriter, NothingIsWrittenWhileTheCoreIsStopped)
{
    Bench bench;
    bench.probe.stop();
    for (const auto& done :
         {bench.writer.setBand(stage(dsp::test::kFreeStage), referenceBand()),
          bench.writer.restoreBand(stage(dsp::test::kFreeStage))}) {
        ASSERT_FALSE(done);
        EXPECT_EQ(done.error(), dsp::DspError::CoreNotRunning);
    }
    EXPECT_TRUE(bench.log.empty());
}

/// A bus error is passed on and the safeload is never triggered.
// uses-cert: stamp GOLD 9E31-1B39-422F-857A
TEST(EqWriter, BusErrorIsPassedOn)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kSecondCall);
    const auto done = bench.writer.restoreBand(stage(dsp::test::kFreeStage));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(bench.bus.writes().size(), dsp::test::kSecondCall);
}

/// A cell that does not read back as written fails the command: the last
/// word of the stage counts as much as the first.
// uses-cert: stamp GOLD 356E-E633-7F93-E10A
TEST(EqWriter, ADifferentReadBackIsAMismatch)
{
    for (std::size_t slot = 0; slot < dsp::kEqCoefficientCount; ++slot) {
        Bench bench;
        bench.bus.corrupt(static_cast<std::uint16_t>(
            dsp::test::kEqBases[dsp::test::kFreeStage] + slot));
        const auto done = bench.writer.setBand(
            stage(dsp::test::kFreeStage), referenceBand());
        ASSERT_FALSE(done) << slot;
        EXPECT_EQ(done.error(), dsp::DspError::ReadbackMismatch);
    }
}

/// A failed read back is no success either.
// uses-cert: stamp GOLD 2C23-ADDE-A047-03CD
TEST(EqWriter, AFailedReadBackIsPassedOn)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kEqWrites + 1);
    const auto done = bench.writer.restoreBand(stage(dsp::test::kFreeStage));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
}
