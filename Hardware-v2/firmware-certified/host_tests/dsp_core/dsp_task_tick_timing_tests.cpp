// uses-cert: stamp-file GOLD 7536-023D-A60D-C2C0
/// @file
/// Host tests of the time the DSP task tick takes for each command.

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>

#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "one_band_fixture.hpp"
#include "timed_bench.hpp"

namespace {

using dsp::CommandKind;
using dsp::test::oneBand;
using dsp::test::TimedBench;
using Ms = core::Delay<core::ms>;

/// The writes of a tick, as a duration.
// uses-cert: stamp GOLD E5A8-C96B-C29A-9917
Ms millisecondsOf(std::size_t writes)
{
    return Ms{static_cast<core::ms::Rep>(writes)};
}

/// Serves one command of a kind and expects its writes as its time.
// uses-cert: stamp GOLD 6B80-72CB-1A2C-3E12
void expectTimed(dsp::AudioCommand command, CommandKind kind)
{
    TimedBench bench;
    const std::size_t writes = bench.ticked(command);
    ASSERT_GT(writes, 0U);
    EXPECT_EQ(bench.longest(kind), millisecondsOf(writes));
}

}  // namespace

// uses-cert: stamp GOLD 3E80-2724-44E0-741C
TEST(DspTaskTick, EveryServedCommandIsTimed)
{
    expectTimed(dsp::Mute{}, CommandKind::Switch);
    expectTimed(dsp::SetVolumeDb{dsp::test::kMidDb},
                CommandKind::Volume);
    expectTimed(dsp::SetSourceIndex{dsp::SourceIndex::Bluetooth},
                CommandKind::Route);
    expectTimed(dsp::ChangeFeature{oneBand()},
                CommandKind::Curve);
    expectTimed(dsp::mixer::MixCommand{dsp::mixer::LoadCorrection{
                    dsp::SpeakerCorrection::flat(dsp::MixerOutput::Esp32)}},
                CommandKind::Correction);
}

/// What the gate carries out of a command it refuses takes its time too.
// uses-cert: stamp GOLD C2F4-8095-71B4-A551
TEST(DspTaskTick, WhatClosesOfARefusedCommandIsTimed)
{
    namespace scene = dsp::mixer::scene;
    TimedBench bench;
    bench.hold.hold(dsp::HoldReason::Stopping);
    const std::size_t writes = bench.ticked(dsp::mixer::MixCommand{
        dsp::mixer::EditScene{{
            scene::SetOutputRouting{
                dsp::MixerOutput::Esp32, dsp::mixer::StereoRouting::Mono},
            scene::SetInputMute{
                dsp::MixerInput::Radio, dsp::MuteState::Muted}}}});
    ASSERT_GT(writes, 0U);
    EXPECT_EQ(bench.longest(CommandKind::Scene), millisecondsOf(writes));
}

// uses-cert: stamp GOLD 02F5-4AAE-F152-D2BD
TEST(DspTaskTick, ACommandRefusedWithoutRunningIsNotTimed)
{
    TimedBench bench;
    bench.hold.hold(dsp::HoldReason::Stopping);
    EXPECT_EQ(bench.ticked(dsp::Unmute{}), 0U);
    EXPECT_EQ(bench.longest(CommandKind::Switch), Ms{0});
}

// uses-cert: stamp GOLD 368E-7A18-6520-A687
TEST(DspTaskTick, ACommandRefusedForTheStateIsNotTimed)
{
    TimedBench bench;
    bench.board.power.switchOff();
    bench.ticked(dsp::Mute{});
    EXPECT_EQ(bench.longest(CommandKind::Switch), Ms{0});
}
