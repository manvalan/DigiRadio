// uses-cert: stamp-file GOLD 81A3-4446-FB04-588F
/// @file
/// The DSP task on fake hardware, shared by the host tests of its tick and
/// of the adapters that command it.
#pragma once

#include <chrono>
#include <cstdint>
#include <expected>

#include "dsp/dsp_task_tick.hpp"
#include "dsp/meter_demand.hpp"
#include "dsp/meter_sweeper.hpp"
#include "dsp/safeload.hpp"
#include "dsp/sound_controls.hpp"
#include "dsp/path_controls.hpp"
#include "dsp_test_constants.hpp"
#include "service_bench.hpp"
#include "sound_test_constants.hpp"

namespace dsp::test {

/// A task with no long work.
// uses-cert: stamp GOLD 205C-B450-B89C-9B7F
class NoJob : public dsp::IDspJob {
public:
    // uses-cert: stamp GOLD D099-6274-A320-0363
    void step(dsp::BootInstant /*now*/) override {}
};

/// The service with the meters: their demand and their sweeper.
// uses-cert: stamp GOLD F004-3DB4-7384-4AD8
struct MeterBench : dsp::test::Bench {
    /// Whether anyone asks for the meters.
    dsp::MeterDemand demand;
    /// The sweeper of the meters.
    dsp::MeterSweeper sweeper{{parts.bus, board.delay, board.clock, demand}};
    /// Single cells.
    dsp::CellAccess cells{{parts.bus, board.delay, parts.probe}};
};

/// The service with its controls, mailbox, snapshot and tick.
// uses-cert: stamp GOLD D380-5CA5-5FCA-31A5
struct TaskBench : MeterBench {
    /// A chip holding the start volume, with the source not muted.
    // uses-cert: stamp GOLD AA09-17BF-6087-F67A
    TaskBench()
    {
        preload(dsp::test::kMasterVolLeftCell, dsp::test::kStartWord);
        preload(dsp::test::kMasterVolRightCell, dsp::test::kStartWord);
        preload(dsp::test::kSourceMuteLeftCell, dsp::test::kUnityCell);
        preload(dsp::test::kSourceMuteRightCell, dsp::test::kUnityCell);
        preload(dsp::test::kSpreadCell, dsp::test::kSpreadShippedWord);
        preload(dsp::test::kBassTableLastCell,
                dsp::test::kBassTableShippedLast);
    }

    /// Puts one word in a cell of the chip.
    // uses-cert: stamp GOLD DCC3-C6E2-8560-DD43
    void preload(std::uint16_t cell, std::int32_t word)
    {
        const auto bytes = dsp::cellBytes(word);
        board.bus.preload(cell, {bytes.begin(), bytes.end()});
    }

    /// Gives the command to the task, ticks once and returns its answer.
    // uses-cert: stamp GOLD 8FC1-6864-10C8-9C8D
    std::expected<void, dsp::DspError> served(dsp::AudioCommand command)
    {
        const auto ticket = mailbox.submit(command).value();
        task.tick();
        return mailbox.awaitResult(ticket, std::chrono::milliseconds{});
    }

    /// Controls of the running program.
    dsp::AudioControls controls{{parts.bus, board.delay, parts.probe}};
    /// Commands of the other tasks.
    dsp::AudioMailbox mailbox;
    /// Published status.
    dsp::AudioSnapshot snapshot;
    /// Enhancement and dynamics commands.
    dsp::SoundControls effects{{parts.bus, board.delay, parts.probe},
                               controls};
    /// Path commands.
    dsp::PathControls paths{{parts.bus, board.delay, parts.probe}, controls};
    /// Long work of the task: none.
    NoJob job;
    /// The tick under test.
    dsp::DspTaskTick task{{service, controls, mailbox, snapshot, board.clock,
                           {effects, paths, sound.features, cells},
                           {origin, job}},
                          sweeper};
};

}  // namespace dsp::test
