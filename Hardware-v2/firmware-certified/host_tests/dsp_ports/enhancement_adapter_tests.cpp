// uses-cert: stamp-file GOLD A64E-03F0-27EC-188E
/// @file
/// Host tests of the enhancement levels over the DSP task.

#include <gtest/gtest.h>

#include <functional>
#include <thread>
#include <variant>
#include <vector>

#include "dsp_ports/enhancement_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "safeload_log.hpp"
#include "scripted_dsp.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

namespace {

using api::EnhanceKind;
using api::PortFailure;
using dsp::DspState;
using dsp_ports::test::ScriptedDsp;

/// A level of the route.
// uses-cert: stamp GOLD 5A85-DB3B-70AC-9862
api::EnhanceLevel routeLevel(int percent)
{
    return api::EnhanceLevel::make(static_cast<std::uint8_t>(percent))
        .value();
}

/// An adapter over a status the test publishes.
// uses-cert: stamp GOLD 2B88-B024-BE98-6830
struct AdapterBench {
    /// Publishes a state; the audio is known.
    // uses-cert: stamp GOLD DF4E-6D08-07B4-EE91
    void publish(DspState state)
    {
        snapshot.publish({state, std::nullopt, dsp::AudioSettings{
            dsp_ports::test::kOtherDb, false, dsp::SourceIndex::Radio}});
    }

    /// Commands of the adapter.
    dsp::AudioMailbox mailbox;
    /// Status the adapter reads.
    dsp::AudioSnapshot snapshot;
    /// The adapter under test.
    dsp_ports::EnhancementAdapter adapter{mailbox, snapshot};
};

/// The one sound command a level of this effect gives.
// uses-cert: stamp GOLD BEF2-F0E1-46D4-39C0
dsp::SoundCommand commandFor(EnhanceKind kind, int percent)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox};
    EXPECT_TRUE(bench.adapter.setLevel(kind, routeLevel(percent)));
    const auto sent = chip.commands();
    EXPECT_EQ(sent.size(), 1U);
    return std::get<dsp::SoundCommand>(sent.at(0));
}

/// Stereo is the spread of the program.
// uses-cert: stamp GOLD 3282-20E5-928F-485C
TEST(EnhancementAdapter, StereoSetsTheSpread)
{
    const auto command =
        commandFor(EnhanceKind::Stereo, dsp_ports::test::kSomeLevel);
    const auto* spread = std::get_if<dsp::SetSpread>(&command);
    ASSERT_NE(spread, nullptr);
    EXPECT_EQ(spread->level.percent(), dsp_ports::test::kSomeLevel);
}

/// Bass is the dynamic bass boost, as the legacy firmware had it, not the
/// bass enhancer.
// uses-cert: stamp GOLD 1CCE-8C89-CD3C-27CB
TEST(EnhancementAdapter, BassSetsTheBassBoost)
{
    const auto command =
        commandFor(EnhanceKind::Bass, dsp_ports::test::kSomeLevel);
    const auto* boost = std::get_if<dsp::SetBassBoost>(&command);
    ASSERT_NE(boost, nullptr);
    EXPECT_EQ(boost->level.percent(), dsp_ports::test::kSomeLevel);
}

/// A chip that does not run is sent nothing.
// uses-cert: stamp GOLD 2222-00DA-F5AC-AF49
TEST(EnhancementAdapter, ADspThatDoesNotRunIsSentNothing)
{
    for (const auto& [state, failure] :
         {std::pair{DspState::AnalogOff, PortFailure::AnalogOff},
          std::pair{DspState::Booting, PortFailure::NotBooted}}) {
        AdapterBench bench;
        bench.publish(state);
        ScriptedDsp chip{bench.mailbox};
        const auto done = bench.adapter.setLevel(
            EnhanceKind::Bass, routeLevel(dsp_ports::test::kSomeLevel));
        ASSERT_FALSE(done);
        EXPECT_EQ(done.error(), failure);
        EXPECT_TRUE(chip.commands().empty());
    }
}

/// What the chip refuses is told as the other audio routes tell it.
// uses-cert: stamp GOLD 9836-E5DD-F593-A6BF
TEST(EnhancementAdapter, AFailedCommandIsTranslated)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox, std::unexpected(dsp::DspError::Busy)};
    const auto done = bench.adapter.setLevel(
        EnhanceKind::Stereo, routeLevel(dsp_ports::test::kSomeLevel));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), PortFailure::Unavailable);
}

/// The tone and the factory reset are not offered, and nothing is sent.
// uses-cert: stamp GOLD 642E-01DF-BF5A-3904
TEST(EnhancementAdapter, BeepAndResetAreNotOffered)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox};
    EXPECT_EQ(bench.adapter.setBeep(api::BeepState::On).error(),
              PortFailure::Unavailable);
    EXPECT_EQ(bench.adapter.resetProfile().error(),
              PortFailure::Unavailable);
    EXPECT_TRUE(chip.commands().empty());
}

/// Sets both effects and returns the levels the chip is then read to hold.
// uses-cert: stamp GOLD 764A-DA7C-E5A7-1B3E
std::pair<int, int> readBack(dsp_ports::EnhancementAdapter& adapter,
                             const dsp::AudioSnapshot& snapshot, int percent)
{
    const auto level = routeLevel(percent);
    EXPECT_TRUE(adapter.setLevel(EnhanceKind::Stereo, level));
    EXPECT_TRUE(adapter.setLevel(EnhanceKind::Bass, level));
    const auto held = snapshot.latest().enhancements;
    EXPECT_TRUE(held);
    if (!held) {
        return {};
    }
    return {held->stereo.percent(), held->bass.percent()};
}

/// On the DSP task, every level is read back as it was set, from 0 to full,
/// and the bass enhancer switch is left to the program.
// uses-cert: stamp GOLD 0ED6-0C4A-1746-1E78
TEST(EnhancementAdapter, EveryLevelIsReadBackAsItWasSet)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    {
        const std::jthread task(dsp_ports::test::runTask,
                                std::ref(bench.task));
        dsp_ports::EnhancementAdapter adapter{bench.mailbox,
                                              bench.snapshot};
        for (int percent = dsp::test::kLevelNone;
             percent <= dsp::test::kLevelFull; ++percent) {
            const auto held = readBack(adapter, bench.snapshot, percent);
            EXPECT_EQ(held, std::pair(percent, percent));
        }
    }
    EXPECT_TRUE(dsp::test::wordsOf(bench.board.bus,
                                   dsp::test::kEnhancerSwitchCell)
                    .empty());
}

}  // namespace
