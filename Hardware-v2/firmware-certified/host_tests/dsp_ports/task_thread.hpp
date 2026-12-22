// uses-cert: stamp-file GOLD 8DD5-A98F-9A62-043C
/// @file
/// The DSP task in a thread of its own, shared by the end to end tests.
#pragma once

#include <stop_token>
#include <thread>

#include "dsp/dsp_task_tick.hpp"

namespace dsp_ports::test {

/// Ticks until asked to stop.
// uses-cert: stamp GOLD 5F47-90D0-C561-29C3
inline void runTask(const std::stop_token& stop, dsp::DspTaskTick& task)
{
    while (!stop.stop_requested()) {
        task.tick();
        std::this_thread::yield();
    }
}

}  // namespace dsp_ports::test
