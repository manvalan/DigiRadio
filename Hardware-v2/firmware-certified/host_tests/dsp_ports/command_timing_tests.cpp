// uses-cert: stamp-file GOLD BFB6-4CEC-BD7A-BECE
/// @file
/// Host tests that each mixer command fits in its timeout, its worst
/// failure and repair included. They live here: the waits are of dsp_core
/// and the timeouts of dsp_ports, and dsp_core must not depend on
/// dsp_ports.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <functional>
#include <string>
#include <utility>
#include <utility>

#include "command_timing_test_constants.hpp"
#include "crossfade_timing_test_constants.hpp"
#include "desk_bench.hpp"
#include "dsp/correction_constants.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "mixing_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::mixer::MixScene;
using dsp::mixer::MixCommand;

/// The desk of the scenes over a fake chip.
// uses-cert: stamp GOLD 7BCD-C6DA-EAC6-BE82
struct TimedBench : DeskBench {
    dsp::FeatureApplier features{banks};
    MixingBench mixing{{chip.safeload, chip.bus, chip.delay, desk, features,
                        banks, inputs}};

    /// What the log took: its waits and its transfers.
    // uses-cert: stamp GOLD 5E81-EC80-622E-3CDA
    std::chrono::microseconds cost() const
    {
        const std::string head{dsp_ports::test::kLoggedWaitMs};
        std::chrono::microseconds total{0};
        for (const auto& entry : chip.log) {
            if (entry.starts_with(head)) {
                total += std::chrono::milliseconds{
                    std::stoul(entry.substr(head.size()))};
            }
        }
        return total + dsp_ports::test::kTransferAllowance * transfers();
    }

    // uses-cert: stamp GOLD 7F7F-0802-26EC-E38B
    std::size_t transfers() const
    {
        return chip.logged("bus.write") + chip.logged("bus.read");
    }
};

/// Every strip that may be written at that gain and mute.
// uses-cert: stamp GOLD 3AFC-546D-4DC6-8177
MixScene everyStripAt(dsp::mixer::ChannelGain gain, dsp::MuteState mute,
                      dsp::mixer::StereoRouting routing)
{
    MixScene scene =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
    for (const auto input : {MixerInput::Radio, MixerInput::Bluetooth,
                             MixerInput::Esp32}) {
        scene = scene.withInput(input, {gain, mute});
    }
    for (const auto output : {MixerOutput::Toslink, MixerOutput::Esp32}) {
        scene = *scene.withOutput(output,
            {gain, mute, routing, scene.output(output).power});
    }
    return scene;
}

/// From that scene the command, failing on that transfer (none for 0).
// uses-cert: stamp GOLD 722A-508B-B220-7C5D
std::chrono::microseconds costOfCommand(
    const MixScene& from, const MixCommand& command, std::size_t failing)
{
    TimedBench bench;
    bench.desk.adopt(from);
    if (failing != 0) {
        bench.chip.bus.failOnCall(failing);
    }
    static_cast<void>(bench.mixing.scenes.run(command));
    return bench.cost();
}

/// The longest the command takes, over a failure on every transfer.
// uses-cert: stamp GOLD 85AC-476F-A402-D9D7
std::chrono::microseconds worstOf(
    const MixScene& from, const MixCommand& command)
{
    TimedBench bench;
    bench.desk.adopt(from);
    EXPECT_TRUE(bench.mixing.scenes.run(command));
    auto worst = bench.cost();
    for (std::size_t at = 1; at <= bench.transfers(); ++at) {
        worst = std::max(worst, costOfCommand(from, command, at));
    }
    return worst;
}

/// The need of a command beside the measured worst.
// uses-cert: stamp GOLD 718D-D985-C37E-3E3D
std::chrono::microseconds needOf(std::chrono::microseconds worst)
{
    return worst + dsp_ports::test::kTaskMargin;
}

/// Writing the stored strips on a new program, failing on that transfer
/// (none for 0).
// uses-cert: stamp GOLD 0A6A-FE84-F3B9-3F99
std::pair<std::chrono::microseconds, std::size_t> restoreCost(
    const MixScene& stored, std::size_t failing)
{
    TimedBench bench;
    bench.mixing.scenes.seed({stored, std::nullopt,
        dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt,
        dsp::mixer::OutputPower::Off, dsp::SourceIndex::Bluetooth,
        {dsp::SpeakerCorrection::flat(MixerOutput::BtSpeaker),
         dsp::SpeakerCorrection::flat(MixerOutput::Toslink),
         dsp::SpeakerCorrection::flat(MixerOutput::Esp32)}});
    if (failing != 0) {
        bench.chip.bus.failOnCall(failing);
    }
    static_cast<void>(bench.mixing.scenes.restore());
    return {bench.cost(), bench.transfers()};
}

/// The restore is part of the start-up of the chip, in one tick of the task:
/// with a correction of each output and the curve it stays far from the
/// heartbeat.
// uses-cert: stamp GOLD 64C3-517E-2BC6-8C81
TEST(CommandTiming, TheRestoreOfTheStoredSoundIsFarFromTheHeartbeat)
{
    const MixScene stored = everyStripAt(
        stripGain(dsp_ports::test::kLoudestStrip), dsp::MuteState::Passing,
        dsp::mixer::StereoRouting::Mono);
    auto [worst, transfers] = restoreCost(stored, 0);
    for (std::size_t at = 1; at <= transfers; ++at) {
        worst = std::max(worst, restoreCost(stored, at).first);
    }
    const auto needed = needOf(worst)
        + dsp::kMixerStripCount * dsp_ports::kCorrectionCommandTimeout
        + dsp_ports::kCurveCommandTimeout;
    RecordProperty("need_us", static_cast<int>(worst.count()));
    EXPECT_LT(needed, std::chrono::milliseconds{
                          boot::kHeartbeatTimeout.value()} / 2);
}

// uses-cert: stamp GOLD 705C-5095-1722-FBEF
TEST(CommandTiming, TheLongestChangeOfSceneEndsInTheSceneTimeout)
{
    const auto lowest = dsp::mixer::kClosedChannel;
    const auto highest = stripGain(dsp_ports::test::kLoudestStrip);
    const MixScene from = everyStripAt(lowest, dsp::MuteState::Muted,
                                       dsp::mixer::StereoRouting::Mono);
    const MixScene to = everyStripAt(highest, dsp::MuteState::Passing,
                                     dsp::mixer::StereoRouting::Stereo);
    const auto needed = needOf(worstOf(from, dsp::mixer::RecallScene{
        dsp::mixer::FactoryScene::Radio, to}))
        + dsp_ports::test::kPowerSwitchAllowance;
    RecordProperty("need_us", static_cast<int>(needed.count()));
    EXPECT_LE(needed, dsp_ports::kSceneCommandTimeout);
    EXPECT_GT(needed + dsp_ports::test::kCommandSlack,
              dsp_ports::kSceneCommandTimeout);
}

// uses-cert: stamp GOLD 9E5F-47C2-1119-038D
TEST(CommandTiming, AChangeOfCurveEndsInTheCurveTimeout)
{
    const MixScene radio =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
    const auto needed = needOf(worstOf(radio, dsp::mixer::ShapeEq{
        dsp::factoryCurve(dsp::FactoryPreset::Rock),
        dsp::FactoryPreset::Rock}));
    RecordProperty("need_us", static_cast<int>(needed.count()));
    // No upper bound here: the wait is set above the bench on purpose,
    // until the longest command time is read on a board.
    EXPECT_LE(needed, dsp_ports::kCurveCommandTimeout);
}

/// The five bands of the profile, each away from flat.
// uses-cert: stamp GOLD 719D-FFDE-4A67-DF3B
dsp::ProfileBands everyProfileBand()
{
    dsp::ProfileBands bands;
    for (std::size_t band = 0; band < bands.stages.size(); ++band) {
        bands.stages[band] = dsp::EqBandSetting::make(
            dsp_ports::test::kProfileCentresHz[band],
            dsp_ports::test::kProfileQ,
            dsp_ports::test::kProfileGainsDb[band]).value();
    }
    return bands;
}

/// The bands of the profile over the flat sound, failing on that transfer
/// (none for 0).
// uses-cert: stamp GOLD 7EBD-0BE9-D086-4AB8
std::pair<std::chrono::microseconds, std::size_t> profileCost(
    std::size_t failing)
{
    TimedBench bench;
    bench.desk.adopt(
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio));
    if (failing != 0) {
        bench.chip.bus.failOnCall(failing);
    }
    const auto done = bench.features.change(everyProfileBand());
    EXPECT_EQ(done.has_value(), failing == 0);
    return {bench.cost(), bench.transfers()};
}

/// The profile of the app changes the bands as the curve command does: the
/// same wait serves both.
// uses-cert: stamp GOLD 7E08-025A-2D4B-051F
TEST(CommandTiming, AChangeOfBandsFromTheProfileEndsInTheCurveTimeout)
{
    auto [worst, transfers] = profileCost(0);
    for (std::size_t at = 1; at <= transfers; ++at) {
        worst = std::max(worst, profileCost(at).first);
    }
    const auto needed = needOf(worst);
    RecordProperty("need_us", static_cast<int>(needed.count()));
    EXPECT_LE(needed, dsp_ports::kCurveCommandTimeout);
}

// uses-cert: stamp GOLD 8378-8F9B-7606-65E1
TEST(CommandTiming, TheLongestCorrectionEndsInTheCorrectionTimeout)
{
    const MixScene radio =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
    const auto needed = needOf(worstOf(radio, dsp::mixer::LoadCorrection{
        dsp::SpeakerCorrection::flat(MixerOutput::BtSpeaker)}));
    RecordProperty("need_us", static_cast<int>(needed.count()));
    EXPECT_LE(needed, dsp_ports::kCorrectionCommandTimeout);
    EXPECT_GT(needed + dsp_ports::test::kCommandSlack,
              dsp_ports::kCorrectionCommandTimeout);
}

}  // namespace
