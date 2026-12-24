// uses-cert: stamp-file GOLD F5E8-169F-A370-0C78
/// @file
/// The DSP task in a thread of its own, shared by the end to end tests.
#pragma once

#include <stop_token>
#include <thread>

#include "dsp/dsp_task_tick.hpp"

namespace dsp_ports::test {

/// Ticks until asked to stop.
// uses-cert: stamp GOLD 0F13-56B1-79B6-5EB2
inline void runTask(const std::stop_token& stop, dsp::DspTaskTick& task)
{
    while (!stop.stop_requested()) {
        task.tick();
        std::this_thread::yield();
    }
}

}  // namespace dsp_ports::test
