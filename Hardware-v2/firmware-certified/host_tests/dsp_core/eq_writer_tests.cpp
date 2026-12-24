// uses-cert: stamp-file GOLD B9BC-6A7A-D15B-FBDC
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
// uses-cert: stamp GOLD 1B9C-C89B-52B9-4D53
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
// uses-cert: stamp GOLD D13E-8A1A-4AF3-8C94
dsp::EqBandSetting referenceBand()
{
    return dsp::EqBandSetting::make(dsp::test::kRefCenterHz, dsp::test::kRefQ,
                                    dsp::test::kRefGainDb)
        .value();
}

/// The stage with this index.
// uses-cert: stamp GOLD 9FB1-80E8-852C-270F
dsp::EqStage stage(std::size_t index)
{
    return dsp::EqStage::make(index).value();
}

/// Checks that the bus saw exactly one safeload of five words at the base.
// uses-cert: stamp GOLD F9B2-C20F-5983-99C1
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
// uses-cert: stamp GOLD E0C6-1C7B-0AB3-D84A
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
// uses-cert: stamp GOLD 2883-B860-07E5-0A8D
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
// uses-cert: stamp GOLD BF1D-4C52-BC0D-5CC5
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
// uses-cert: stamp GOLD DD30-FE78-BD39-1912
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
// uses-cert: stamp GOLD B9C6-B44F-8C3C-E0B8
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
// uses-cert: stamp GOLD 450B-2BC1-259F-C6B5
TEST(EqWriter, RestoreWritesTheShippedWords)
{
    for (std::size_t index = 0; index < dsp::test::kEqStages; ++index) {
        Bench bench;
        ASSERT_TRUE(bench.writer.restoreBand(stage(index))) << index;
        expectOneSafeload(bench, dsp::test::kEqBases[index], shipped(index));
    }
}

/// With the core stopped nothing touches the bus.
// uses-cert: stamp GOLD 513E-C9AA-FBAC-3CB0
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
// uses-cert: stamp GOLD 3924-80B7-0922-22D9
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
// uses-cert: stamp GOLD ABD8-2E00-90CB-8806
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
// uses-cert: stamp GOLD 47D9-C894-6138-1E59
TEST(EqWriter, AFailedReadBackIsPassedOn)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kEqWrites + 1);
    const auto done = bench.writer.restoreBand(stage(dsp::test::kFreeStage));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
}
