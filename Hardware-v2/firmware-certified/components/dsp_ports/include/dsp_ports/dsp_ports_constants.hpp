// uses-cert: stamp-file GOLD 558F-26AB-3D40-F246
/// @file
/// Waits and fixed audio settings of the DSP adapters. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <chrono>
#include <string_view>

#include "api/api_constants.hpp"
#include "core/quantity.hpp"

namespace dsp_ports {

/// Longest wait for the DSP task to answer one command of source or volume
/// sent by the audio control of the HTTP layer.
constexpr std::chrono::milliseconds kCommandTimeout{900};

/// Longest wait of one command of a change of source: mute, route or unmute.
constexpr std::chrono::milliseconds kSwitchCommandTimeout{250};

/// Longest wait for the answer to a change of the sound: a few ticks of the
/// task, its writes included. With two commands of kCommandTimeout, the most
/// one call needs, it stays within the reply time of the HTTP ports.
constexpr std::chrono::milliseconds kSoundCommandTimeout{180};

/// Most commands of one change of the mixer: a trim for each input, the
/// source mute, the volume and the output mute.
constexpr int kMixerCommandsPerRequest = 6;

/// Time the source selector allows the profile sink: it waits with its own
/// mutex held.
constexpr std::chrono::milliseconds kProfileReplyBound{400};

/// Longest wait for the one command that writes a profile: a tick of the
/// task (50 ms) and at most fourteen safeloads. It ends 20 ms before
/// kProfileReplyBound, for a waiter that wakes late.
constexpr std::chrono::milliseconds kProfileCommandTimeout{380};

/// Calibration of the inputs Radio, Bluetooth and Esp32, in the order of
/// dsp::TrimInput: what the level of a source is relative to. The program
/// ships every trim at 0 dB and nothing sets a calibration yet.
constexpr std::array<core::Level<core::ddB>, 3> kInputCalibration{
    core::Level<core::ddB>{0}, core::Level<core::ddB>{0},
    core::Level<core::ddB>{0}};

/// Longest wait of a volume set, which the services and the HTTP layer ask.
constexpr std::chrono::milliseconds kVolumeTimeout{800};

/// A change of source asks mute, route, the profile, unmute and the volume,
/// one after the other. Even when each takes all it may, with this margin
/// for the work between them, it ends within the reply time of the ports.
constexpr int kSwitchCommandsPerChange = 3;
constexpr std::chrono::milliseconds kSourceChangeMargin{20};
static_assert(kSwitchCommandsPerChange * kSwitchCommandTimeout
                      + kProfileReplyBound + kVolumeTimeout
                      + kSourceChangeMargin
                  <= std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "a change of source must end within the time of its ports");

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

/// Oldest sweep of the meters the app is shown: three sweep periods.
constexpr std::chrono::milliseconds kMeterMaxAge{3000};

/// Name of the health member of the SigmaStudio+ bridge.
constexpr std::string_view kBridgeSectionName = "sigma_bridge";

/// Health texts of dsp::BridgeState, in its order.
constexpr std::array<std::string_view, 3> kBridgeStateTokens{
    "closed", "listening", "connected"};

/// Health texts of dsp::ProgramOrigin, in its order.
constexpr std::array<std::string_view, 2> kProgramOriginTokens{
    "firmware", "foreign"};

/// Health texts of dsp::BridgeCloseReason, in its order.
constexpr std::array<std::string_view, 6> kBridgeCloseTokens{"none",
    "command", "idle", "analog_off", "update_started", "listen_failed"};

}  // namespace dsp_ports
