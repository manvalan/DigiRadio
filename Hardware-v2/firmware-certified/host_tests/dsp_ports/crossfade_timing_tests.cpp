// uses-cert: stamp-file GOLD 3BA2-63BA-1F1F-4C5E
/// @file
/// Host tests that a crossfade of program v6 fits in the time of one command
/// of a change of source. They live here: the waits are of dsp_core and the
/// timeout of dsp_ports, and dsp_core must not depend on dsp_ports.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

#include "crossfade_timing_test_constants.hpp"
#include "dsp/beep_route.hpp"
#include "dsp/source_crossfade.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "scene_bench.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MuteState;
using dsp::mixer::SourceChange;
using dsp_ports::test::kLoudestStrip;

/// Every wait in milliseconds of the log, in order.
// uses-cert: stamp GOLD EAC9-6076-287E-CF1A
std::vector<std::chrono::milliseconds> waitsOf(const StripChip& chip)
{
    const auto head = dsp_ports::test::kLoggedWaitMs;
    std::vector<std::chrono::milliseconds> waits;
    for (const auto& entry : chip.log) {
        if (entry.starts_with(head)) {
            waits.emplace_back(std::stoul(entry.substr(head.size())));
        }
    }
    return waits;
}

// uses-cert: stamp GOLD 4645-B3E8-3B1F-E956
class CrossfadeTiming : public ::testing::Test {
protected:
    StripChip chip_;
    dsp::mixer::InputStripWriter inputs_{chip_.safeload, chip_.delay};
    dsp::mixer::SourceCrossfade crossfade_{inputs_};

    /// The bus transfers of that change when nothing fails.
    // uses-cert: stamp GOLD F715-60B8-20D7-ADE2
    static std::size_t transfersOf(
        const MixScene& playing, const SourceChange& change)
    {
        StripChip chip;
        dsp::mixer::InputStripWriter inputs{chip.safeload, chip.delay};
        dsp::mixer::SourceCrossfade crossfade{inputs};
        EXPECT_TRUE(
            crossfade.fade(playing, change, boostOf(kSceneNoBoost)));
        return chip.bus.writes().size();
    }

    /// Radio to Bluetooth at that gain, from that scene.
    // uses-cert: stamp GOLD 06EA-53E0-465C-09E9
    std::chrono::milliseconds waitedToPhone(
        const MixScene& playing, core::Level<core::ddB> level)
    {
        const SourceChange change{
            MixerInput::Radio, MixerInput::Bluetooth, stripGain(level)};
        EXPECT_TRUE(
            crossfade_.fade(playing, change, boostOf(kSceneNoBoost)));
        std::chrono::milliseconds total{0};
        for (const auto wait : waitsOf(chip_)) {
            total += wait;
        }
        return total;
    }
};

// uses-cert: stamp GOLD D3FB-9B21-2881-D4E4
TEST_F(CrossfadeTiming, RadioToPhoneAtUnityWaitsAbout135Milliseconds)
{
    EXPECT_EQ(waitedToPhone(radioScene(), kStripUnity),
              dsp_ports::test::kUnityCrossfadeWaits);
}

/// The longest way of both inputs, and a new input that must be unmuted.
// uses-cert: stamp GOLD D2DB-1C8A-42E2-54A6
TEST_F(CrossfadeTiming, TheLongestCrossfadeEndsWithinTheSwitchCommand)
{
    const auto playing = radioScene()
        .withInput(MixerInput::Radio,
                   {stripGain(kLoudestStrip), MuteState::Passing})
        .withInput(MixerInput::Bluetooth,
                   {stripGain(kLoudestStrip), MuteState::Muted});
    EXPECT_LT(waitedToPhone(playing, kLoudestStrip),
              dsp_ports::kRouteCommandTimeout);
    EXPECT_EQ(std::ranges::max(waitsOf(chip_)),
              dsp_ports::test::kLongestFadeWait);
}

/// What the bus took for that log: its waits and its transfers.
// uses-cert: stamp GOLD AF53-8D5D-DA98-F6D4
std::chrono::microseconds costOf(const StripChip& chip)
{
    std::chrono::microseconds total{0};
    for (const auto wait : waitsOf(chip)) {
        total += wait;
    }
    const auto transfers = chip.logged("bus.write") + chip.logged("bus.read");
    return total + dsp_ports::test::kTransferAllowance * transfers;
}

/// Radio to a muted phone, both at the highest boost: the longest way of
/// both inputs, and a new input that must be opened.
// uses-cert: stamp GOLD D26C-E838-C607-5AB9
MixScene loudestScene()
{
    return radioScene()
        .withInput(MixerInput::Radio,
                   {stripGain(kLoudestStrip), MuteState::Passing})
        .withInput(MixerInput::Bluetooth,
                   {stripGain(kLoudestStrip), MuteState::Muted});
}

/// That change failing on that transfer and brought back; its cost.
// uses-cert: stamp GOLD 07BF-4C70-3BD9-918E
std::chrono::microseconds failedAndSettled(std::size_t failing)
{
    StripChip chip;
    dsp::mixer::InputStripWriter inputs{chip.safeload, chip.delay};
    dsp::mixer::SourceCrossfade crossfade{inputs};
    chip.bus.failOnCall(failing);
    EXPECT_FALSE(crossfade.fade(loudestScene(), {MixerInput::Radio,
        MixerInput::Bluetooth, stripGain(kLoudestStrip)},
        boostOf(kSceneNoBoost)));
    EXPECT_TRUE(crossfade.settle());
    return costOf(chip);
}

/// What the gate of the beep and its duck add to the command that leaves it.
// uses-cert: stamp GOLD DB50-97DB-1350-D21C
std::chrono::microseconds beepCost()
{
    StripChip chip;
    dsp::BeepRoute beep{chip.safeload};
    EXPECT_TRUE(beep.start());
    const auto started = costOf(chip);
    EXPECT_TRUE(beep.stop());
    EXPECT_TRUE(beep.release());
    return costOf(chip) - started;
}

/// The worst command of a change of source: the longest crossfade fails on
/// any of its transfers and is brought back inside the same command, with
/// the writes of the beep and a margin for the tick of the task.
// uses-cert: stamp GOLD 3DA3-D15E-1B9E-DE65
TEST_F(CrossfadeTiming, TheWorstCommandOfAChangeEndsInTheRouteTimeout)
{
    const std::size_t transfers = transfersOf(loudestScene(),
        {MixerInput::Radio, MixerInput::Bluetooth,
         stripGain(kLoudestStrip)});
    std::chrono::microseconds worst{0};
    for (std::size_t failing = 1; failing <= transfers; ++failing) {
        worst = std::max(worst, failedAndSettled(failing));
    }
    const auto needed = worst + beepCost() + dsp_ports::test::kTaskMargin;
    RecordProperty("worst_us", static_cast<int>(needed.count()));
    EXPECT_LE(needed, dsp_ports::kRouteCommandTimeout);
    EXPECT_GT(needed + dsp_ports::test::kTimeoutSlack,
              dsp_ports::kRouteCommandTimeout);
}

}  // namespace
