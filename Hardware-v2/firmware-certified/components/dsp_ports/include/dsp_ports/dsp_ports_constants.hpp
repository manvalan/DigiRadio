// uses-cert: stamp-file GOLD D3CA-9B98-320B-AAD1
/// @file
/// Waits and fixed audio settings of the DSP adapters. Values only: no
/// function lives here.
#pragma once

#include <chrono>

#include "api/api_constants.hpp"

namespace dsp_ports {

/// Longest wait for the DSP task to answer one command of source or volume.
constexpr std::chrono::milliseconds kCommandTimeout{900};

/// Longest wait for the answer to a change of the sound: a few ticks of the
/// task, its writes included. With two commands of kCommandTimeout, the most
/// one call needs, it stays within the reply time of the HTTP ports.
constexpr std::chrono::milliseconds kSoundCommandTimeout{180};

/// Steps in one unit of the numbers of the audio profile, as the JSON writes
/// them: api::kMaxDecimals decimals for a gain, api::kFineDecimals for a Q.
/// What the app is shown is rounded so, and comes back equal.
constexpr double kGainStepsPerDb = 100;
constexpr double kQStepsPerUnit = 1000;

/// Volume the app is shown for a silent chip: the bottom of the range it
/// sends, so that its slider reads zero.
constexpr double kShownSilenceDb = api::kGainDbRange.min;

/// How far a gain or a Q may be from the sound of the program and still be
/// the same sound, and the error of the subtraction that compares them.
constexpr double kSameSoundTolerance = 0.01;
constexpr double kSubtractionSlack = 1e-9;

}  // namespace dsp_ports
