// uses-cert: stamp-file SILVER 4962-16F1-7B61-5143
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
// uses-cert: stamp SILVER D7A2-BC96-78C0-70D4
class FakeUpdate : public dsp::IUpdateActivity {
public:
    // uses-cert: stamp SILVER B015-E992-CFB0-E1CC
    /// Receiving when set, or once the watched bus has taken a write more
    /// than it had when the watch began.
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
// uses-cert: stamp GOLD 17C2-61F4-C9F4-6D2B
struct TaskBench : GateBench {
    /// A chip holding the start volume, with the source not muted.
    // uses-cert: stamp GOLD 4559-C6F2-4602-59FD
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
    dsp::PathControls paths{{parts.bus, board.delay, parts.probe}, controls};
    /// Long work of the task: none.
    NoJob job;
    /// The tick under test.
    dsp::DspTaskTick task{{service, controls, mailbox, snapshot, board.clock,
                           {effects, paths, sound.features},
                           {origin, job, hold, update}},
                          sweeper};
};

}  // namespace dsp::test
