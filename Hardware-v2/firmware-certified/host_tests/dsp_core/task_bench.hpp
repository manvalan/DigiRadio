// uses-cert: stamp-file GOLD EFE1-91D0-C094-AF2E
/// @file
/// The DSP task on fake hardware, shared by the host tests of its tick and
/// of the adapters that command it.
#pragma once

#include <cstdint>

#include "dsp/dsp_task_tick.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/safeload.hpp"
#include "dsp_test_constants.hpp"
#include "service_bench.hpp"

namespace dsp::test {

/// The equalizer of the running program and the owner of the wanted sound.
// uses-cert: stamp GOLD 7DDD-AD00-9A01-17D5
struct SoundBench {
    /// Over the bus and delay of the task.
    // uses-cert: stamp GOLD A3F2-5675-362F-1206
    SoundBench(dsp::IAdauBus& bus, dsp::IDspDelay& delay,
               const dsp::ICoreProbe& probe)
        : safeload(bus, delay), stages(safeload, bus, probe) {}

    /// Safeload over the bus.
    dsp::SafeloadWriter safeload;
    /// Loads the stages.
    dsp::VerifiedStageWriter stages;
    /// EQ of the program.
    dsp::EqWriter eq{stages};
    /// The wanted sound.
    dsp::FeatureApplier features{eq};
};

/// The service with its controls, mailbox, snapshot and tick.
// uses-cert: stamp GOLD 710F-A8C4-819B-53D5
struct TaskBench : dsp::test::Bench {
    /// A chip holding the start volume, with the source not muted.
    // uses-cert: stamp GOLD 07C2-649D-CE6C-20B1
    TaskBench()
    {
        preload(dsp::test::kMasterVolLeftCell, dsp::test::kStartWord);
        preload(dsp::test::kMasterVolRightCell, dsp::test::kStartWord);
        preload(dsp::test::kSourceMuteLeftCell, dsp::test::kUnityCell);
        preload(dsp::test::kSourceMuteRightCell, dsp::test::kUnityCell);
    }

    /// Puts one word in a cell of the chip.
    // uses-cert: stamp GOLD DCC3-C6E2-8560-DD43
    void preload(std::uint16_t cell, std::int32_t word)
    {
        const auto bytes = dsp::cellBytes(word);
        board.bus.preload(cell, {bytes.begin(), bytes.end()});
    }

    /// Controls of the running program.
    dsp::AudioControls controls{{parts.bus, board.delay, parts.probe}};
    /// Commands of the other tasks.
    dsp::AudioMailbox mailbox;
    /// Published status.
    dsp::AudioSnapshot snapshot;
    /// Equalizer and wanted sound.
    SoundBench sound{parts.bus, board.delay, parts.probe};
    /// The tick under test.
    dsp::DspTaskTick task{
        {service, controls, mailbox, snapshot, board.clock, sound.features}};
};

}  // namespace dsp::test
