// uses-cert: stamp-file GOLD 3411-A53F-35EE-4289
/// @file
/// Host tests of a change of scene that is never left applied in part.

#include <algorithm>

#include <gtest/gtest.h>

#include "chip_scene.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/scene_playback.hpp"
#include "dsp/scene_transition.hpp"
#include "mix_desk_test_constants.hpp"
#include "mixing_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::mixer::MixScene;
namespace scene = dsp::mixer::scene;

/// The radio scene, which plays first.
// uses-cert: stamp GOLD B758-3C84-A18F-4D82
MixScene before()
{
    return dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
}

/// Radio closed, Bluetooth open, the ESP32 output lower and muted.
// uses-cert: stamp GOLD 0B30-181E-57E0-E064
MixScene after()
{
    const MixScene phone =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Bluetooth);
    auto line = phone.output(MixerOutput::Esp32);
    line.level = stripGain(kMixLoweredLevel);
    line.mute = dsp::MuteState::Muted;
    return *phone.withOutput(MixerOutput::Esp32, line);
}

/// A chip playing the radio scene, and the playback over it.
// uses-cert: stamp GOLD DA57-D87D-4C3C-4414
struct PlaybackBench {
    // uses-cert: stamp GOLD A6DC-FFAE-0945-9CDD
    PlaybackBench() { preload(chip.bus, before()); }

    /// Plays the move to the new scene.
    // uses-cert: stamp GOLD D5D1-BC78-7FA2-D03B
    std::expected<void, dsp::DspError> play()
    {
        const auto flat = dsp::mixer::EqBoost::fixed(dsp::mixer::kUnityLevel);
        const auto steps = scene::transition(before(), after(), flat);
        return playback.play({playing, steps, flat});
    }

    /// Transfers so far.
    // uses-cert: stamp GOLD 3C15-8ACA-8170-C3E6
    std::size_t transfers() const
    {
        return chip.logged("bus.write") + chip.logged("bus.read");
    }

    StripChip chip;
    SilentSpeaker speaker;
    SilentPower power;
    dsp::mixer::InputStripWriter inputs{chip.safeload, chip.delay};
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
    scene::ScenePlayback playback{{inputs, outputs, power}};
    MixScene playing = before();
};

/// The words of those gains, given in tenths of a dB, in order.
// uses-cert: stamp GOLD B1CA-B81A-8007-006A
std::vector<std::int32_t> wordsAtTenths(std::span<const std::int32_t> gains)
{
    std::vector<std::int32_t> words;
    for (const std::int32_t tenths : gains) {
        words.push_back(wordAt(core::Level<core::ddB>{tenths}));
    }
    return words;
}

/// The transfers of a move that works.
// uses-cert: stamp GOLD 2D7F-CF5E-0592-7359
std::size_t transfersOfAMove()
{
    PlaybackBench bench;
    EXPECT_TRUE(bench.play());
    return bench.transfers();
}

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

// uses-cert: stamp GOLD A3B9-2FE1-9FCF-9303
TEST(ScenePlayback, TodayTheWayBackFromAHalfFallStartsFromClosed)
{
    PlaybackBench bench;
    bench.chip.bus.failOnCall(kTransferRadioFallStepTen);
    ASSERT_FALSE(bench.play());
    auto want = wordsAtTenths(kTenthsFallToStepTen);
    const auto back = wordsAtTenths(kTenthsRiseFromClosed);
    want.insert(want.end(), back.begin(), back.end());
    const auto radio = dsp::mixer::kInputVolumeCells.front().left;
    EXPECT_EQ(wordsOf(bench.chip.bus, radio), want);
}

// uses-cert: stamp GOLD B8CA-8263-EADD-0B87
TEST(ScenePlayback, TodayTheWayBackFromAHalfRiseDropsToClosedAtOnce)
{
    PlaybackBench bench;
    bench.chip.bus.failOnCall(kTransferBluetoothRiseStepTen);
    ASSERT_FALSE(bench.play());
    const auto rise = wordsAtTenths(kTenthsRiseFromClosed);
    std::vector<std::int32_t> want(
        rise.begin(), rise.begin() + kTenthsFallToStepTen.size());
    want.push_back(wordAt(kStripClosed));
    const auto phone = dsp::mixer::kInputVolumeCells[1].left;
    EXPECT_EQ(wordsOf(bench.chip.bus, phone), want);
}
