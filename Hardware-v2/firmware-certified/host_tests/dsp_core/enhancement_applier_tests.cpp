// uses-cert: stamp-file GOLD 6555-2EAE-89EB-60F5
/// @file
/// Host tests of the wanted and written levels of the stereo and bass
/// effects.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_read.hpp"
#include "dsp/core_probe.hpp"
#include "dsp/enhancement_applier.hpp"
#include "safeload_log.hpp"
#include "service_bench.hpp"
#include "sound_test_constants.hpp"

namespace {

using dsp::EnhanceTarget;

/// A level of the right range.
// uses-cert: stamp GOLD 03E6-AA9C-6F27-096A
dsp::EnhanceLevel level(int percent)
{
    return dsp::EnhanceLevel::make(percent).value();
}

/// The applier over a chip whose core runs.
// uses-cert: stamp GOLD 8361-CE5D-67A8-16A2
struct ApplierBench {
    /// A chip that answers as a running one.
    // uses-cert: stamp GOLD CF53-D13C-0963-7C6A
    ApplierBench()
    {
        board.bus.serve(dsp::test::kCoreStatusAddress,
            dsp::test::registerBytes(dsp::test::kCoreRunning));
    }

    /// Transfers asked of the bus so far.
    // uses-cert: stamp GOLD 117E-B34C-24E5-6087
    [[nodiscard]] std::size_t transfers() const
    {
        return static_cast<std::size_t>(std::ranges::count_if(board.log,
            [](const auto& call) { return call.starts_with("bus."); }));
    }

    /// The word the chip holds in a cell.
    // uses-cert: stamp GOLD 1862-D85D-9754-CD26
    std::int32_t held(std::uint16_t cell)
    {
        return dsp::readCellWord(board.bus, cell).value();
    }

    /// The fake hardware.
    dsp::test::Board board;
    /// Core probe of the controls.
    dsp::CoreProbe probe{board.registers};
    /// Keeper of the user's mute.
    dsp::AudioControls controls{{board.bus, board.delay, probe}};
    /// The applier under test.
    dsp::EnhancementApplier applier{board.bus, board.delay, controls};
};

}  // namespace

/// A level already on the chip is neither written nor muted for.
// uses-cert: stamp GOLD CEA4-1FE8-38F6-5164
TEST(EnhancementApplier, TheSameBassBoostTwiceTouchesNothing)
{
    ApplierBench bench;
    const auto half = level(dsp::test::kLevelHalf);
    ASSERT_TRUE(bench.applier.change(EnhanceTarget::BassBoost, half));
    const auto loads = dsp::test::loadedCells(bench.board.bus).size();
    const auto transfers = bench.transfers();
    ASSERT_TRUE(bench.applier.change(EnhanceTarget::BassBoost, half));
    EXPECT_EQ(dsp::test::loadedCells(bench.board.bus).size(), loads);
    EXPECT_EQ(bench.transfers(), transfers);
}

/// Each effect keeps its own wanted level.
// uses-cert: stamp GOLD 7F23-EF32-DC18-C97D
TEST(EnhancementApplier, KeepsTheWantedLevelOfEachEffect)
{
    ApplierBench bench;
    EXPECT_FALSE(bench.applier.wanted(EnhanceTarget::Spread));
    ASSERT_TRUE(bench.applier.change(
        EnhanceTarget::Spread, level(dsp::test::kLevelHalf)));
    EXPECT_EQ(bench.applier.wanted(EnhanceTarget::Spread),
              level(dsp::test::kLevelHalf));
    EXPECT_FALSE(bench.applier.wanted(EnhanceTarget::BassBoost));
    EXPECT_EQ(bench.held(dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
}

/// A seeded level waits for reapply.
// uses-cert: stamp GOLD 3B20-CDE3-A6BE-B5C4
TEST(EnhancementApplier, SeedWritesNothingUntilReapply)
{
    ApplierBench bench;
    bench.applier.seed(EnhanceTarget::Spread, level(dsp::test::kLevelHalf));
    EXPECT_EQ(bench.transfers(), 0U);
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.held(dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
}

/// An effect never chosen is not written.
// uses-cert: stamp GOLD 0984-31E9-ABE8-4C55
TEST(EnhancementApplier, NothingChosenNothingWritten)
{
    ApplierBench bench;
    bench.applier.invalidate();
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.transfers(), 0U);
}

/// After invalidate every wanted level is written again, once.
// uses-cert: stamp GOLD D8BD-A5C5-93F2-8956
TEST(EnhancementApplier, InvalidateMakesReapplyWriteAgain)
{
    ApplierBench bench;
    const auto half = level(dsp::test::kLevelHalf);
    ASSERT_TRUE(bench.applier.change(EnhanceTarget::Spread, half));
    const auto loads = dsp::test::loadedCells(bench.board.bus).size();
    bench.applier.invalidate();
    ASSERT_TRUE(bench.applier.reapply());
    const auto again = dsp::test::loadedCells(bench.board.bus).size();
    EXPECT_GT(again, loads);
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(dsp::test::loadedCells(bench.board.bus).size(), again);
}

/// The first failure ends reapply and leaves the rest for the next one.
// uses-cert: stamp GOLD C004-C3AC-F8ED-D1F9
TEST(EnhancementApplier, ReapplyStopsAtTheFirstFailure)
{
    ApplierBench bench;
    bench.applier.seed(EnhanceTarget::Spread, level(dsp::test::kLevelHalf));
    bench.applier.seed(EnhanceTarget::BassBoost, level(0));
    bench.board.bus.failOnCall(1);
    EXPECT_EQ(bench.applier.reapply().error(), dsp::DspError::Spi);
    EXPECT_EQ(bench.transfers(), 1U);
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.held(dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
    EXPECT_EQ(bench.held(dsp::test::kBassTableLastCell),
              dsp::test::kUnityCell);
}

/// A failed write is reported and the same command writes again.
// uses-cert: stamp GOLD 0102-B48F-1E47-C5BC
TEST(EnhancementApplier, AFailedWriteIsWrittenAgainByTheSameCommand)
{
    ApplierBench bench;
    const auto half = level(dsp::test::kLevelHalf);
    bench.board.bus.failOnCall(1);
    EXPECT_EQ(bench.applier.change(EnhanceTarget::Spread, half).error(),
              dsp::DspError::Spi);
    ASSERT_TRUE(bench.applier.change(EnhanceTarget::Spread, half));
    EXPECT_EQ(bench.held(dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
}

/// After a failure the chip may hold neither level: the new one stays
/// wanted and stale.
// uses-cert: stamp GOLD 77BA-FE2F-7CF7-523B
TEST(EnhancementApplier, AFailedWriteStaysStale)
{
    ApplierBench bench;
    const auto half = level(dsp::test::kLevelHalf);
    ASSERT_TRUE(bench.applier.change(EnhanceTarget::Spread, level(0)));
    bench.board.bus.failOnCall(bench.transfers() + 1);
    ASSERT_FALSE(bench.applier.change(EnhanceTarget::Spread, half));
    EXPECT_EQ(bench.applier.wanted(EnhanceTarget::Spread), half);
    ASSERT_TRUE(bench.applier.reapply());
    EXPECT_EQ(bench.held(dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
}

/// Going back to the level before a failure writes it too.
// uses-cert: stamp GOLD F806-495F-D648-BF0C
TEST(EnhancementApplier, TheLevelBeforeAFailureIsWrittenAgain)
{
    ApplierBench bench;
    ASSERT_TRUE(bench.applier.change(EnhanceTarget::Spread, level(0)));
    bench.board.bus.failOnCall(bench.transfers() + 1);
    ASSERT_FALSE(bench.applier.change(
        EnhanceTarget::Spread, level(dsp::test::kLevelHalf)));
    const auto before = bench.transfers();
    ASSERT_TRUE(bench.applier.change(EnhanceTarget::Spread, level(0)));
    EXPECT_GT(bench.transfers(), before);
}
