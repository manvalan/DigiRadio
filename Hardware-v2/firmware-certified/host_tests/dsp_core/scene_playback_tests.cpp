// uses-cert: stamp-file GOLD E09D-CD7B-618F-D14C
/// @file
/// Host tests of a change of scene that is never left applied in part.

#include <gtest/gtest.h>

#include "scene_playback_bench.hpp"

namespace {

using namespace dsp::test;

}  // namespace

// uses-cert: stamp GOLD D57B-888A-344F-08B0
TEST(ScenePlayback, AMoveLeavesTheNewScene)
{
    PlaybackBench bench;
    ASSERT_TRUE(bench.play());
    EXPECT_EQ(heldLike(bench.chip.bus, after()), cellsOf(after()));
}

// uses-cert: stamp GOLD C3E5-A681-0674-5EF1
TEST(ScenePlayback, AFailureAtAnyTransferBringsThePreviousSceneBack)
{
    const std::size_t count = transfersOfAMove();
    for (std::size_t transfer = 1; transfer <= count; ++transfer) {
        PlaybackBench bench;
        bench.chip.bus.failOnCall(transfer);
        ASSERT_FALSE(bench.play()) << transfer;
        ASSERT_FALSE(bench.playback.pending()) << transfer;
        ASSERT_EQ(heldLike(bench.chip.bus, before()), cellsOf(before()))
            << transfer;
    }
}

// uses-cert: stamp GOLD E203-4505-9646-A6E6
TEST(ScenePlayback, AWayBackThatFailsIsFinishedBySettle)
{
    PlaybackBench bench;
    const std::size_t middle = transfersOfAMove() / 2;
    bench.chip.bus.failOnCall(middle, middle + 1);
    ASSERT_FALSE(bench.play());
    ASSERT_TRUE(bench.playback.pending());
    ASSERT_TRUE(bench.playback.settle());
    EXPECT_FALSE(bench.playback.pending());
    EXPECT_EQ(heldLike(bench.chip.bus, before()), cellsOf(before()));
}
