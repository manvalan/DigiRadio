// uses-cert: stamp-file GOLD F3F1-CBC8-F3D7-FB8F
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
// uses-cert: stamp GOLD A6AC-14FC-757B-A23E
TEST_F(CrossfadeTiming, TheLongestCrossfadeEndsWithinTheSwitchCommand)
{
    const auto playing = radioScene()
        .withInput(MixerInput::Radio,
                   {stripGain(kLoudestStrip), MuteState::Passing})
        .withInput(MixerInput::Bluetooth,
                   {stripGain(kLoudestStrip), MuteState::Muted});
    EXPECT_LT(waitedToPhone(playing, kLoudestStrip),
              dsp_ports::kSwitchCommandTimeout);
    EXPECT_EQ(std::ranges::max(waitsOf(chip_)),
              dsp_ports::test::kLongestFadeWait);
}

/// The worst command of a change of source: the longest crossfade fails at
/// its last transfer and is brought back inside the same command.
// uses-cert: stamp GOLD 7D16-C155-56B3-2C66
TEST_F(CrossfadeTiming, AFailedCrossfadeAndItsRepairEndInTheSwitchCommand)
{
    const auto playing = radioScene()
        .withInput(MixerInput::Radio,
                   {stripGain(kLoudestStrip), MuteState::Passing})
        .withInput(MixerInput::Bluetooth,
                   {stripGain(kLoudestStrip), MuteState::Muted});
    const SourceChange change{MixerInput::Radio, MixerInput::Bluetooth,
                              stripGain(kLoudestStrip)};
    chip_.bus.failOnCall(transfersOf(playing, change));
    ASSERT_FALSE(
        crossfade_.fade(playing, change, boostOf(kSceneNoBoost)));
    ASSERT_TRUE(crossfade_.settle());
    std::chrono::milliseconds total{0};
    for (const auto wait : waitsOf(chip_)) {
        total += wait;
    }
    EXPECT_LT(total, dsp_ports::kSwitchCommandTimeout);
}

}  // namespace
