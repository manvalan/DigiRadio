// uses-cert: stamp-file GOLD A6FD-9EC4-396B-C4A0
/// @file
/// Host tests of the time the DSP task tick takes for each command.

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>

#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "one_band_fixture.hpp"
#include "task_bench.hpp"

namespace {

using dsp::CommandKind;
using dsp::test::oneBand;
using Ms = core::Delay<core::ms>;

/// The clock of the bench, on which every write on the bus takes 1 ms.
// uses-cert: stamp GOLD 8D64-C20B-3693-4490
class WriteClock : public dsp::IDspClock {
public:
    /// The board must outlive the clock.
    // uses-cert: stamp GOLD C7F2-B8A0-8F8F-9529
    explicit WriteClock(const dsp::test::Board& board) : board_(board) {}

    /// The time of the board and of its writes so far.
    // uses-cert: stamp GOLD 0129-FB9E-3ED5-6095
    [[nodiscard]] dsp::BootInstant now() const override
    {
        return board_.clock.now().after(
            std::chrono::milliseconds{board_.bus.writes().size()});
    }

private:
    const dsp::test::Board& board_;
};

/// The task bench, its tick timed by the writes and already started.
// uses-cert: stamp GOLD F6C3-FCF1-1DE2-4882
struct TimedBench : dsp::test::TaskBench {
    // uses-cert: stamp GOLD BB53-B05A-CBAB-C005
    TimedBench() { timed.tick(); }

    /// Gives the command, ticks once and returns the writes of the tick.
    // uses-cert: stamp GOLD DF2C-AD44-C859-2FC3
    std::size_t ticked(dsp::AudioCommand command)
    {
        const std::size_t before = board.bus.writes().size();
        const auto ticket = mailbox.submit(command).value();
        timed.tick();
        static_cast<void>(
            mailbox.awaitResult(ticket, dsp::test::kNoWait));
        return board.bus.writes().size() - before;
    }

    /// The longest of the kind, as published.
    // uses-cert: stamp GOLD AF83-49BF-0838-1573
    [[nodiscard]] Ms longest(CommandKind kind) const
    {
        return snapshot.longest().of(kind);
    }

    /// The time on which every write takes 1 ms.
    WriteClock time{board};
    /// The tick under test.
    dsp::DspTaskTick timed{{service, controls, mailbox, snapshot, time,
                            {effects, paths, sound.features,
                             sound.mixing.scenes},
                            {origin, job, hold, update}},
                           sweeper};
};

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
