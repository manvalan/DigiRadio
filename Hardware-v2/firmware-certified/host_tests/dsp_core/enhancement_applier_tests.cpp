// uses-cert: stamp-file GOLD 14DF-33BE-D974-7322
/// @file
/// Host tests of the wanted and written levels of the stereo and bass
/// effects.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_read.hpp"
#include "dsp/core_probe.hpp"
#include "dsp/dsp_service_constants.hpp"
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
// uses-cert: stamp GOLD F281-6649-D496-E615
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

    /// One look of the task at this time, with a write that would fail;
    /// true when a write was tried.
    // uses-cert: stamp GOLD C138-1C4F-5B85-33B6
    bool triesAt(std::chrono::milliseconds now)
    {
        const auto before = transfers();
        board.bus.failOnCall(before + 1);
        applier.retry(dsp::BootInstant{now});
        return transfers() > before;
    }

    /// Lets the wait of one retry pass, checking that nothing is tried
    /// before its end.
    // uses-cert: stamp GOLD 60F8-EF85-65EE-D75D
    void expectRetryAfter(
        std::chrono::milliseconds& now, std::chrono::milliseconds wait)
    {
        EXPECT_FALSE(triesAt(now));
        now += wait;
        EXPECT_FALSE(triesAt(now - std::chrono::milliseconds{1}));
        EXPECT_TRUE(triesAt(now));
    }

    /// Every retry there is, each after its wait.
    // uses-cert: stamp GOLD BF03-28A2-4B89-ED9E
    void expectAllRetries(std::chrono::milliseconds& now)
    {
        for (const auto wait : dsp::kEnhanceRetryWaits) {
            expectRetryAfter(now, wait);
        }
        now += dsp::kSnapshotStale;
        EXPECT_FALSE(triesAt(now));
        EXPECT_FALSE(triesAt(now + dsp::kSnapshotStale));
    }

    /// A spread whose write fails.
    // uses-cert: stamp GOLD 31EC-924C-DD4D-3E1F
    void failSpread()
    {
        board.bus.failOnCall(transfers() + 1);
        EXPECT_FALSE(applier.change(
            EnhanceTarget::Spread, level(dsp::test::kLevelHalf)));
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

/// A failed write is tried again three times, each after a longer wait, and
/// then no more; it stays marked.
// uses-cert: stamp GOLD 9DFA-8A03-FA96-3D94
TEST(EnhancementApplier, RetriesThreeTimesWithGrowingWaits)
{
    ApplierBench bench;
    bench.failSpread();
    std::chrono::milliseconds now{};
    bench.expectAllRetries(now);
    EXPECT_FALSE(bench.applier.pending());
    EXPECT_EQ(bench.applier.staleCause(), dsp::DspError::Spi);
    EXPECT_TRUE(std::ranges::is_sorted(dsp::kEnhanceRetryWaits));
}

/// A retry that is done ends it and clears the mark.
// uses-cert: stamp GOLD CCD8-4F15-8FC0-B0DE
TEST(EnhancementApplier, ARetryThatIsDoneClearsTheMark)
{
    ApplierBench bench;
    bench.failSpread();
    bench.applier.retry(dsp::BootInstant{});
    bench.applier.retry(
        dsp::BootInstant{dsp::kEnhanceRetryWaits.front()});
    EXPECT_EQ(bench.held(dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
    EXPECT_FALSE(bench.applier.pending());
    EXPECT_FALSE(bench.applier.staleCause());
}

/// A level never tried is written at the first look.
// uses-cert: stamp GOLD B584-BB78-9597-8421
TEST(EnhancementApplier, AStaleEffectNeverTriedIsWrittenAtOnce)
{
    ApplierBench bench;
    bench.applier.seed(EnhanceTarget::Spread, level(dsp::test::kLevelHalf));
    bench.applier.retry(dsp::BootInstant{});
    EXPECT_EQ(bench.held(dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
}

/// After a download the retries start over.
// uses-cert: stamp GOLD D7C9-250E-C052-3D4F
TEST(EnhancementApplier, ADownloadGivesTheRetriesBack)
{
    ApplierBench bench;
    bench.failSpread();
    std::chrono::milliseconds now{};
    bench.expectAllRetries(now);
    bench.applier.invalidate();
    EXPECT_TRUE(bench.triesAt(now));
    bench.expectAllRetries(now);
}

/// A new command for the effect does too, even at the same level.
// uses-cert: stamp GOLD 08A7-9B22-40B6-467C
TEST(EnhancementApplier, ANewCommandGivesTheRetriesBack)
{
    ApplierBench bench;
    bench.failSpread();
    std::chrono::milliseconds now{};
    bench.expectAllRetries(now);
    bench.failSpread();
    bench.expectAllRetries(now);
}
