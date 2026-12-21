// uses-cert: stamp-file GOLD 3E9B-F76B-B6EB-C98D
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

/// The service with its controls, mailbox, snapshot and tick.
// uses-cert: stamp GOLD BBBC-BB26-8F70-E79C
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

    /// Controls over the service.
    dsp::AudioControls controls{{board.bus, board.delay, service}};
    /// Commands of the other tasks.
    dsp::AudioMailbox mailbox;
    /// Published status.
    dsp::AudioSnapshot snapshot;
    /// The tick under test.
    dsp::DspTaskTick task{{service, controls, mailbox, snapshot}};
};

}  // namespace dsp::test
