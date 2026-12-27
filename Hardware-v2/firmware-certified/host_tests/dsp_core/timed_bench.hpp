// uses-cert: stamp-file GOLD 6121-7412-3EF9-1EDC
/// @file
/// The DSP task timed by its writes on the bus, shared by the host tests of
/// the command times.
#pragma once

#include <chrono>
#include <cstddef>

#include "mailbox_test_constants.hpp"
#include "task_bench.hpp"

namespace dsp::test {

/// The clock of the bench, on which every write on the bus takes 1 ms.
// uses-cert: stamp GOLD 45CF-E80A-483C-160D
class WriteClock : public dsp::IDspClock {
public:
    /// The board must outlive the clock.
    // uses-cert: stamp GOLD AE35-3988-0B37-DD6C
    explicit WriteClock(const Board& board) : board_(board) {}

    /// The time of the board and of its writes so far.
    // uses-cert: stamp GOLD 0BDA-B97E-FB9A-ED44
    [[nodiscard]] dsp::BootInstant now() const override
    {
        return board_.clock.now().after(
            std::chrono::milliseconds{board_.bus.writes().size()});
    }

private:
    const Board& board_;
};

/// The task bench, its tick timed by the writes and already started.
// uses-cert: stamp GOLD 875F-E9D6-4C93-C3DC
struct TimedBench : TaskBench {
    // uses-cert: stamp GOLD 30D4-F6A6-3A90-9181
    TimedBench() { timed.tick(); }

    /// Gives the command, ticks once and returns the writes of the tick.
    // uses-cert: stamp GOLD F615-D00F-B8B8-6B8B
    std::size_t ticked(dsp::AudioCommand command)
    {
        const std::size_t before = board.bus.writes().size();
        const auto ticket = mailbox.submit(command).value();
        timed.tick();
        static_cast<void>(
            mailbox.awaitResult(ticket, kNoWait));
        return board.bus.writes().size() - before;
    }

    /// The longest of the kind, as published.
    // uses-cert: stamp GOLD 78FE-0562-3BC0-7DD0
    [[nodiscard]] core::Delay<core::ms> longest(
        dsp::CommandKind kind) const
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

}  // namespace dsp::test
