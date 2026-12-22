// uses-cert: stamp-file GOLD 0706-FF88-0CFE-A37C
/// @file
/// Waits and fixed audio settings of the DSP adapters. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <chrono>
#include <string_view>

#include "api/api_constants.hpp"

namespace dsp_ports {

/// Longest wait for the DSP task to answer one command. Two of them, the
/// most one call needs, stay within the reply time of the HTTP ports.
constexpr std::chrono::milliseconds kCommandTimeout{900};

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
