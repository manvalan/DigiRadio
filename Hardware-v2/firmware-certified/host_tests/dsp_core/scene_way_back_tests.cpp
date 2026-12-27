// uses-cert: stamp-file GOLD 23D9-BF24-D218-1732
/// @file
/// Host tests of the words of the way back from a change of scene that failed
/// half way through a glide.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdlib>

#include "dsp/gain_glide.hpp"
#include "scene_playback_bench.hpp"
#include "way_back_test_constants.hpp"

namespace {

using namespace dsp::test;
using Words = std::vector<std::int32_t>;

/// The cells of the two inputs that move.
constexpr dsp::StereoCells kRadio = dsp::mixer::kInputVolumeCells[0];
constexpr dsp::StereoCells kPhone = dsp::mixer::kInputVolumeCells[1];
constexpr dsp::StereoCells kLine = dsp::mixer::kOutputVolumeCells[2];

/// Where the glide of one input is in the move, and its two ends.
// uses-cert: stamp GOLD 51DA-2787-889E-6A17
struct Lane {
    dsp::StereoCells cells;
    std::size_t transfersBefore;
    core::Level<core::ddB> from;
    core::Level<core::ddB> to;

    /// The transfer that triggers the left cell at that step.
    // uses-cert: stamp GOLD 125F-03B1-9AE2-FCCA
    [[nodiscard]] std::size_t leftAt(std::size_t step) const
    {
        return transfersBefore + (step - 1) * kBusWritesOnePairStep
            + kBusWritesOneCell;
    }
};

constexpr Lane kFall{kRadio, 0, kStripUnity, kStripClosed};
constexpr Lane kRise{kPhone, kStepsClosedToUnity * kBusWritesOnePairStep,
    kStripClosed, kStripUnity};

/// The words of the failed move on the left cell of a lane.
// uses-cert: stamp GOLD B877-AFF3-A49C-E375
Words wordsAfterFailing(std::size_t transfer, std::uint16_t cell)
{
    PlaybackBench bench;
    bench.chip.bus.failOnCall(transfer);
    EXPECT_FALSE(bench.play());
    return wordsOf(bench.chip.bus, cell);
}

/// Those words, one list after the other.
// uses-cert: stamp GOLD F635-F657-9BF2-A172
Words joined(Words first, const Words& then)
{
    first.insert(first.end(), then.begin(), then.end());
    return first;
}

/// The words of a glide of its own between two gains.
// uses-cert: stamp GOLD 131B-2639-BD9C-51AD
Words glideWords(core::Level<core::ddB> from, core::Level<core::ddB> to)
{
    StripChip chip;
    dsp::mixer::GainGlide glide{chip.safeload, chip.delay};
    std::array lanes{
        dsp::mixer::GainLane{kRadio, stripGain(from), stripGain(to)}};
    EXPECT_TRUE(glide.run(lanes));
    return wordsOf(chip.bus, kRadio.left);
}

/// The gain of a word of a gain cell, in tenths of a dB.
// uses-cert: stamp GOLD 31AC-0A23-607A-A2BA
std::int32_t tenthsOf(std::int32_t word)
{
    std::int32_t tenths = kStripClosed.value();
    while (wordAt(core::Level<core::ddB>{tenths}) < word) {
        ++tenths;
    }
    return tenths;
}

/// The largest move between two words in a row, from the gain held before.
// uses-cert: stamp GOLD 71B2-52A7-364D-A9CA
std::int32_t largestMove(std::int32_t held, const Words& words)
{
    std::int32_t largest = 0;
    for (const std::int32_t word : words) {
        const std::int32_t next = tenthsOf(word);
        largest = std::max(largest, std::abs(next - held));
        held = next;
    }
    return largest;
}

/// Checks that no volume cell ever moved by more than one step.
// uses-cert: stamp GOLD 2DBB-C2E0-CF40-32B0
void expectNoJump(PlaybackBench& bench)
{
    const auto held = cellsOf(before());
    for (const auto& cells : {kRadio, kPhone, kLine}) {
        for (const std::uint16_t cell : {cells.left, cells.right}) {
            const std::int32_t start = tenthsOf(held.at(cell));
            EXPECT_LE(largestMove(start, wordsOf(bench.chip.bus, cell)),
                kStripLargestStep) << cell;
        }
    }
}

/// Checks the words of both cells when a step of a lane fails.
// uses-cert: stamp GOLD 7431-402F-4967-EDEE
void expectGlideBack(const Lane& lane, std::size_t step)
{
    const Words move = glideWords(lane.from, lane.to);
    const Words done(move.begin(), move.begin() + step);
    const core::Level<core::ddB> reached = step == 1
        ? lane.from
        : core::Level<core::ddB>{tenthsOf(move[step - 2])};
    const Words want = joined(joined(done, {wordAt(reached)}),
        glideWords(reached, lane.from));
    EXPECT_EQ(wordsAfterFailing(lane.leftAt(step), lane.cells.left), want);
    const std::size_t right = lane.leftAt(step) + kBusWritesOneCell;
    EXPECT_EQ(wordsAfterFailing(right, lane.cells.left), want);
    EXPECT_EQ(wordsAfterFailing(right, lane.cells.right), want);
}

/// The transfer that triggers the step of the glide of a cell, found on a
/// move that works.
// uses-cert: stamp GOLD 0DE9-13F0-659F-1D9B
std::size_t triggerOf(std::uint16_t cell, std::size_t step)
{
    PlaybackBench bench;
    EXPECT_TRUE(bench.play());
    const auto target = dsp::cellBytes(cell);
    const auto& writes = bench.chip.bus.writes();
    for (std::size_t at = 0; at < writes.size(); ++at) {
        if (writes[at].address == dsp::kSafeloadTarget
            && std::ranges::equal(writes[at].data, target) && --step == 0) {
            return at + 2;
        }
    }
    return 0;
}

/// The words of a lane whose failed step had arrived at the chip.
// uses-cert: stamp GOLD D3A2-BC63-A80E-E2B1
void expectArrivedIsCovered(const Lane& lane, std::size_t step)
{
    PlaybackBench bench;
    bench.chip.lossy.loseAnswerOfWrite(lane.leftAt(step));
    ASSERT_FALSE(bench.play()) << step;
    EXPECT_FALSE(bench.playback.pending()) << step;
    expectNoJump(bench);
    EXPECT_EQ(heldLike(bench.chip.bus, before()), cellsOf(before()));
}

/// Fails the move there and its way back on every later transfer in turn,
/// then finishes the way back.
// uses-cert: stamp GOLD 4301-45CE-D27F-A0E3
void expectNoJumpOnASecondFailure(std::size_t first)
{
    for (std::size_t second = first + 1;; ++second) {
        SCOPED_TRACE(second);
        PlaybackBench bench;
        bench.chip.bus.failOnCall(first, second);
        ASSERT_FALSE(bench.play());
        if (!bench.playback.pending()) {
            break;
        }
        ASSERT_TRUE(bench.playback.settle());
        expectNoJump(bench);
        ASSERT_EQ(heldLike(bench.chip.bus, before()), cellsOf(before()));
    }
}

}  // namespace

// uses-cert: stamp GOLD 8894-9DF1-A001-BFA7
TEST(ScenePlayback, TheWayBackStartsFromTheGainReached)
{
    const Words want = joined(wordsAtTenths(kTenthsFallToStepTen),
        wordsAtTenths(kTenthsBackFromHalfFall));
    EXPECT_EQ(wordsAfterFailing(kTransferRadioFallStepTen, kRadio.left),
        want);
}

// uses-cert: stamp GOLD 39D2-EA0E-F7FF-422D
TEST(ScenePlayback, AFallFailedAtItsFirstOrLastStepClimbsFromTheStepBefore)
{
    EXPECT_EQ(wordsAfterFailing(kFall.leftAt(1), kRadio.left),
        wordsAtTenths(kTenthsFirstFallAndBack));
    EXPECT_EQ(wordsAfterFailing(
                  kFall.leftAt(kStepsClosedToUnity), kRadio.left),
        joined(wordsAtTenths(kTenthsFallToClosed),
            wordsAtTenths(kTenthsBackFromLastFall)));
}

// uses-cert: stamp GOLD 2E8D-01D1-2F6E-241A
TEST(ScenePlayback, ARiseFailedHalfWayComesDownByItsSteps)
{
    Words want = wordsAtTenths(kTenthsRiseFromClosed);
    want.resize(kTenthsFallToStepTen.size());
    want = joined(want, wordsAtTenths(kTenthsBackFromHalfRise));
    EXPECT_EQ(wordsAfterFailing(kTransferBluetoothRiseStepTen, kPhone.left),
        want);
}

// uses-cert: stamp GOLD 696C-E82E-18C8-A122
TEST(ScenePlayback, ARiseFailedAtItsFirstOrLastStepComesDownFromTheStepBefore)
{
    EXPECT_EQ(wordsAfterFailing(kRise.leftAt(1), kPhone.left),
        wordsAtTenths(kTenthsFirstRiseAndBack));
    EXPECT_EQ(wordsAfterFailing(
                  kRise.leftAt(kStepsClosedToUnity), kPhone.left),
        joined(wordsAtTenths(kTenthsRiseFromClosed),
            wordsAtTenths(kTenthsBackFromLastRise)));
}

// uses-cert: stamp GOLD E318-69EC-96B5-3EF7
TEST(ScenePlayback, FromAnyStepTheWayBackIsOneGlideFromTheGainReached)
{
    for (std::size_t step = 1; step <= kStepsClosedToUnity; ++step) {
        SCOPED_TRACE(step);
        expectGlideBack(kFall, step);
        expectGlideBack(kRise, step);
    }
}

// uses-cert: stamp GOLD 71C5-B2BC-81E4-7308
TEST(ScenePlayback, TheRewriteIsTheFirstCellTheWayBackLoads)
{
    PlaybackBench bench;
    bench.chip.bus.failOnCall(kTransferBluetoothRiseStepTen);
    ASSERT_FALSE(bench.play());
    const auto loaded = bench.chip.loaded();
    const auto failed = std::ranges::find(loaded,
        Loaded{kPhone.left,
            wordsAtTenths(kTenthsRiseFromClosed)
                [kTenthsBackFromHalfRise.size() - 1]});
    ASSERT_NE(failed, loaded.end());
    const Loaded again{kPhone.left, wordsAtTenths(kTenthsBackFromHalfRise)[0]};
    EXPECT_EQ(*(failed + 1), again);
}

// uses-cert: stamp GOLD 2EC0-617E-E00F-A8F8
TEST(ScenePlayback, AnOutputFailedAtAStepIsWrittenAgainAtTheGainReached)
{
    EXPECT_EQ(wordsAfterFailing(
                  triggerOf(kLine.left, kOutputGlideFirstStep), kLine.left),
        wordsAtTenths(kTenthsOutputFirstAndBack));
    EXPECT_EQ(wordsAfterFailing(
                  triggerOf(kLine.left, kOutputGlideLastStep), kLine.left),
        wordsAtTenths(kTenthsOutputLastAndBack));
}

// uses-cert: stamp GOLD 793C-0C2F-97BE-8094
TEST(ScenePlayback, NoFailureMakesAVolumeJump)
{
    for (std::size_t transfer = 1;; ++transfer) {
        SCOPED_TRACE(transfer);
        PlaybackBench bench;
        bench.chip.bus.failOnCall(transfer);
        if (bench.play()) {
            break;
        }
        expectNoJump(bench);
    }
}

// uses-cert: stamp GOLD 02DC-51C5-E9F2-BDA0
TEST(ScenePlayback, AFailedWriteThatArrivedMovesTheLevelByOneStepAtMost)
{
    for (std::size_t step = 1; step <= kStepsClosedToUnity; ++step) {
        SCOPED_TRACE(step);
        expectArrivedIsCovered(kFall, step);
        expectArrivedIsCovered(kRise, step);
    }
}

// uses-cert: stamp GOLD 5CCE-898C-75E5-FDE3
TEST(ScenePlayback, ARewriteThatFailsLeavesTheWayBackPending)
{
    PlaybackBench bench;
    bench.chip.lossy.loseAnswerOfWrite(kTransferRadioFallStepTen);
    bench.chip.bus.failOnCall(kTransferRadioFallStepTen + 1);
    ASSERT_FALSE(bench.play());
    EXPECT_TRUE(bench.playback.pending());
    EXPECT_EQ(dsp::readCellWord(bench.chip.bus, kRadio.left).value(),
        wordsAtTenths(kTenthsFallToStepTen).back());
    ASSERT_TRUE(bench.playback.settle());
    expectNoJump(bench);
    EXPECT_EQ(heldLike(bench.chip.bus, before()), cellsOf(before()));
}

// uses-cert: stamp GOLD 0EA3-4A2A-D24C-2C48
TEST(ScenePlayback, ASecondWayBackKeepsTheGainReached)
{
    PlaybackBench bench;
    bench.chip.bus.failOnCall(kTransferRadioFallStepTen,
        kTransferRadioFallStepTen
            + kWayBackFailedStep * kBusWritesOnePairStep
            + kBusWritesOneCell);
    ASSERT_FALSE(bench.play());
    ASSERT_TRUE(bench.playback.pending());
    ASSERT_TRUE(bench.playback.settle());
    EXPECT_EQ(wordsOf(bench.chip.bus, kRadio.left),
        wordsAtTenths(kTenthsTwoWaysBack));
}

// uses-cert: stamp GOLD E1DA-7B02-D75D-D4F6
TEST(ScenePlayback, NoSecondFailureMakesAVolumeJump)
{
    expectNoJumpOnASecondFailure(kTransferRadioFallStepTen);
    expectNoJumpOnASecondFailure(kTransferBluetoothRiseStepTen);
    expectNoJumpOnASecondFailure(transfersOfAMove());
}
