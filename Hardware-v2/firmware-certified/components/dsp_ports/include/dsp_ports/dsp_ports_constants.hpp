// uses-cert: stamp-file GOLD 92DD-2E09-7B64-894F
/// @file
/// Waits and fixed audio settings of the DSP adapters. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <chrono>

#include "api/api_constants.hpp"
#include "core/quantity.hpp"

namespace dsp_ports {

/// Longest wait for the DSP task to answer one command of source or volume.
constexpr std::chrono::milliseconds kCommandTimeout{900};

/// Longest wait for the answer to a change of the sound: a few ticks of the
/// task, its writes included. With two commands of kCommandTimeout, the most
/// one call needs, it stays within the reply time of the HTTP ports.
constexpr std::chrono::milliseconds kSoundCommandTimeout{180};

/// Time the source selector allows the profile sink: it waits with its own
/// mutex held.
constexpr std::chrono::milliseconds kProfileReplyBound{400};

/// Longest wait for the one command that writes a profile: a tick of the
/// task (50 ms) and at most fourteen safeloads, with room to stay inside
/// kProfileReplyBound.
constexpr std::chrono::milliseconds kProfileCommandTimeout{300};

/// Calibration of the inputs Radio, Bluetooth and Esp32, in the order of
/// dsp::TrimInput: what the level of a source is relative to. The program
/// ships every trim at 0 dB and nothing sets a calibration yet.
constexpr std::array<core::Level<core::ddB>, 3> kInputCalibration{
    core::Level<core::ddB>{0}, core::Level<core::ddB>{0},
    core::Level<core::ddB>{0}};

/// Longest wait of a volume set, which the services and the HTTP layer ask.
constexpr std::chrono::milliseconds kVolumeTimeout{800};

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
