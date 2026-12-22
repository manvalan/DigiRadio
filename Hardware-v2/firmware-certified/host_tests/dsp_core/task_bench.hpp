// uses-cert: stamp-file GOLD 22D9-8621-E670-8E7B
/// @file
/// The DSP task on fake hardware, shared by the host tests of its tick and
/// of the adapters that command it.
#pragma once

#include <cstdint>

#include "dsp/dsp_task_tick.hpp"
#include "dsp/safeload.hpp"
#include "dsp_test_constants.hpp"
#include "service_bench.hpp"

namespace dsp::test {

/// A task with no long work.
// uses-cert: stamp GOLD 205C-B450-B89C-9B7F
class NoJob : public dsp::IDspJob {
public:
    // uses-cert: stamp GOLD D099-6274-A320-0363
    void step(dsp::BootInstant /*now*/) override {}
};

/// The service with its controls, mailbox, snapshot and tick.
// uses-cert: stamp GOLD 78C4-21CA-D0E6-9FC9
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
    /// Long work of the task: none.
    NoJob job;
    /// The tick under test.
    dsp::DspTaskTick task{
        {service, controls, mailbox, snapshot, board.clock, job}};
};

}  // namespace dsp::test
