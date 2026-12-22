// uses-cert: stamp-file GOLD 7342-A475-A8D0-F19B
/// @file
/// Numbers of the DSP task and of its waits. Values only: no function lives
/// here.
#pragma once

#include "core/quantity.hpp"

namespace dsp_shell {

/// Waits shorter than this spin; the others sleep on the RTOS tick.
constexpr core::Delay<core::ms> kBusyWaitBelow{2};

}  // namespace dsp_shell
