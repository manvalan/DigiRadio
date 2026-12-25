// uses-cert: stamp-file GOLD DA91-E873-325D-F1F8
/// @file
/// Host tests of the beep of program v6: the duck and the gate.

#include <vector>

#include <gtest/gtest.h>

#include "desk_test_constants.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/beep_route.hpp"
#include "dsp/cell_read.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"
#include "strip_bench.hpp"
#include "v6_cell_test_constants.hpp"

namespace {

using namespace dsp::test;

/// The beep over the fake chip.
// uses-cert: stamp GOLD D96F-B286-55AC-7F8F
struct BeepBench {
    StripChip chip;
    dsp::BeepRoute beep{chip.safeload};
};

/// Both duck cells at that word.
// uses-cert: stamp GOLD A281-958C-6392-6C20
std::vector<Loaded> ducks(std::int32_t word)
{
    return {{kDuckLeftCell, word}, {kDuckRightCell, word}};
}

}  // namespace

/// The programme is down before the beep sounds.
// uses-cert: stamp GOLD D38A-7009-C1DD-7E8B
TEST(BeepRoute, TheProgrammeGoesDownThenTheGateOpens)
{
    BeepBench bench;
    ASSERT_TRUE(bench.beep.start());
    auto want = ducks(kWordDucked);
    want.push_back({kBeepPressedCellV6, dsp::kBeepOn});
    EXPECT_EQ(bench.chip.loaded(), want);
}

/// Stopping closes the gate only; the release brings the programme back once.
// uses-cert: stamp GOLD 6510-3D5C-DA21-A8BE
TEST(BeepRoute, StopClosesTheGateAndReleaseBringsTheProgrammeBack)
{
    BeepBench bench;
    ASSERT_TRUE(bench.beep.start());
    const auto before = bench.chip.loaded().size();
    ASSERT_TRUE(bench.beep.stop());
    ASSERT_TRUE(bench.beep.release());
    ASSERT_TRUE(bench.beep.release());
    std::vector<Loaded> want{{kBeepPressedCellV6, dsp::kBeepOff}};
    const auto back = ducks(kWordNotDucked);
    want.insert(want.end(), back.begin(), back.end());
    const auto all = bench.chip.loaded();
    EXPECT_EQ(std::vector<Loaded>(all.begin() + before, all.end()), want);
}

/// Without a beep there is nothing to bring back.
// uses-cert: stamp GOLD 071E-59DD-F731-80CC
TEST(BeepRoute, ReleaseWithNoBeepWritesNothing)
{
    BeepBench bench;
    ASSERT_TRUE(bench.beep.release());
    EXPECT_TRUE(bench.chip.loaded().empty());
}

/// A duck that failed half written is still undone.
// uses-cert: stamp GOLD 2D01-4D75-26B1-AB1A
TEST(BeepRoute, AFailedStartIsStillReleased)
{
    BeepBench bench;
    bench.chip.bus.failOnCall(1);
    ASSERT_FALSE(bench.beep.start());
    ASSERT_TRUE(bench.beep.release());
    // Read from the chip: the log of loads cannot pair a broken safeload.
    EXPECT_EQ(dsp::readCellWord(bench.chip.bus, kDuckLeftCell).value(),
              kWordNotDucked);
    EXPECT_TRUE(wordsOf(bench.chip.bus, kBeepPressedCellV6).empty());
}

/// After a download the programme is not down.
// uses-cert: stamp GOLD 68D9-36CF-4577-18CE
TEST(BeepRoute, ResetForgetsTheDuck)
{
    BeepBench bench;
    ASSERT_TRUE(bench.beep.start());
    bench.beep.reset();
    const auto before = bench.chip.loaded().size();
    ASSERT_TRUE(bench.beep.release());
    EXPECT_EQ(bench.chip.loaded().size(), before);
}
