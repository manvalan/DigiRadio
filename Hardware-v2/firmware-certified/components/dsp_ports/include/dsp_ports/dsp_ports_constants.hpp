// uses-cert: stamp-file GOLD 8104-CC1A-C7A3-C1BD
/// @file
/// Waits and fixed audio settings of the DSP adapters. Values only: no
/// function lives here.
#pragma once

#include <chrono>

#include "api/api_constants.hpp"

namespace dsp_ports {

/// Longest wait for the DSP task to answer one command. Two of them, the
/// most one call needs, stay within the reply time of the HTTP ports.
constexpr std::chrono::milliseconds kCommandTimeout{900};

/// Steps in one unit of the numbers of the audio profile, as the JSON writes
/// them: api::kMaxDecimals decimals for a gain, api::kFineDecimals for a Q.
/// What the app is shown is rounded so, and comes back equal.
constexpr double kGainStepsPerDb = 100;
constexpr double kQStepsPerUnit = 1000;

}  // namespace dsp_ports
