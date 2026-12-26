// uses-cert: stamp-file GOLD FD40-9D25-2C1E-2778
/// @file
/// The DSP task on fake hardware, shared by the host tests of its tick and
/// of the adapters that command it.
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>

#include "dsp/dsp_task_tick.hpp"
#include "dsp/meter_demand.hpp"
#include "dsp/meter_sweeper.hpp"
#include "dsp/safeload.hpp"
#include "dsp/sound_controls.hpp"
#include "dsp/path_controls.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "service_bench.hpp"
#include "sound_test_constants.hpp"

namespace dsp::test {

/// A task with no long work.
// uses-cert: stamp GOLD AA1B-6C12-B5F5-F097
class NoJob : public dsp::IDspJob {
public:
    // uses-cert: stamp GOLD BBA6-280E-DBA6-1029
    void step(dsp::BootInstant /*now*/) override {}
};

/// Whether an image is being received, as the test sets it.
// uses-cert: stamp GOLD 9405-3751-706F-0CF6
class FakeUpdate : public dsp::IUpdateActivity {
public:
    /// Receiving when set, or once the watched bus has taken a write more
    /// than it had when the watch began.
    // uses-cert: stamp GOLD EEAA-45F8-328A-32AC
    bool inProgress() const override
    {
        return receiving
            || (watched && watched->writes().size() > writesAtWatch);
    }

    /// Receiving from the start.
    bool receiving{false};
    /// The bus whose next write starts the update; none when empty.
    const dsp::fakes::FakeAdauBus* watched{nullptr};
    /// Its writes when the watch began.
    std::size_t writesAtWatch{0};
};

/// The service with the meters: their demand and their sweeper.
// uses-cert: stamp GOLD BC63-F6B0-4AB5-2C03
struct MeterBench : dsp::test::Bench {
    /// Whether anyone asks for the meters.
    dsp::MeterDemand demand;
    /// The sweeper of the meters.
    dsp::MeterSweeper sweeper{{parts.bus, board.delay, board.clock, demand}};
};

/// The meters with what the gate of the sound asks.
// uses-cert: stamp GOLD 3AAB-AABC-B762-ED6A
struct GateBench : MeterBench {
    /// The reasons that hold the sound.
    dsp::SoundHold hold;
    /// The update the gate asks about.
    FakeUpdate update;
};

/// The service with its controls, mailbox, snapshot and tick.
// uses-cert: stamp GOLD EE62-A8FF-6C7B-6BA3
struct TaskBench : GateBench {
    /// A chip holding the start volume, with the source not muted.
    // uses-cert: stamp GOLD AD0C-CF2F-B293-EB3F
    TaskBench()
    {
        preload(dsp::test::kMasterVolLeftCellV6, dsp::test::kStartWord);
        preload(dsp::test::kMasterVolRightCellV6, dsp::test::kStartWord);
        preload(dsp::test::kSourceMuteLeftCellV6, dsp::test::kUnityCell);
        preload(dsp::test::kSourceMuteRightCellV6, dsp::test::kUnityCell);
        preload(dsp::test::kInputRadioLeftCell, dsp::test::kUnityCell);
        preload(dsp::test::kSpreadCell, dsp::test::kSpreadShippedWord);
        preload(dsp::test::kBassTableLastCell,
                dsp::test::kBassTableShippedLast);
    }

    /// Puts one word in a cell of the chip.
    // uses-cert: stamp GOLD 8ACE-9EDE-92F0-ADBE
    void preload(std::uint16_t cell, std::int32_t word)
    {
        const auto bytes = dsp::cellBytes(word);
        board.bus.preload(cell, {bytes.begin(), bytes.end()});
    }

    /// Gives the command to the task, ticks once and returns its answer.
    // uses-cert: stamp GOLD BC3A-FE2B-80AC-3998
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
    dsp::PathControls paths{
        {parts.bus, board.delay, parts.probe}, controls, sound.desk};
    /// Long work of the task: none.
    NoJob job;
    /// The tick under test.
    dsp::DspTaskTick task{{service, controls, mailbox, snapshot, board.clock,
                           {effects, paths, sound.features,
            sound.mixing.scenes},
                           {origin, job, hold, update}},
                          sweeper};
};

}  // namespace dsp::test
