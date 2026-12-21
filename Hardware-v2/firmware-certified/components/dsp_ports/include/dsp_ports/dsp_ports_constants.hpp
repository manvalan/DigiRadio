// uses-cert: stamp-file GOLD C72A-0204-2524-FF61
/// @file
/// Waits of the DSP adapters. Values only: no function lives here.
#pragma once

#include <chrono>

namespace dsp_ports {

/// Longest wait for the DSP task to answer one command. Two of them, the
/// most one call needs, stay within the reply time of the HTTP ports.
constexpr std::chrono::milliseconds kCommandTimeout{900};

}  // namespace dsp_ports
