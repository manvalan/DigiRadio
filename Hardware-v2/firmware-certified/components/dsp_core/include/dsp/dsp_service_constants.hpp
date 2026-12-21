// uses-cert: stamp-file GOLD 8495-B10D-575D-36CA
/// @file
/// Health texts and task period of the DSP service. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace dsp {

/// Health text of DspState::AnalogOff.
constexpr std::string_view kStateAnalogOffToken = "analog_off";

/// Health text of DspState::Booting.
constexpr std::string_view kStateBootingToken = "booting";

/// Health text of DspState::Loading.
constexpr std::string_view kStateLoadingToken = "loading";

/// Health text of DspState::Running.
constexpr std::string_view kStateRunningToken = "running";

/// Health text of DspState::Failed.
constexpr std::string_view kStateFailedToken = "failed";

/// The health texts, in the order of DspState.
constexpr std::array kStateTokens{kStateAnalogOffToken, kStateBootingToken,
    kStateLoadingToken, kStateRunningToken, kStateFailedToken};

/// Suggested time between two steps of the service. It must stay below the
/// settle time of the analog supply, so that no off-and-on goes unseen.
constexpr std::uint32_t kDspServicePeriodMs = 50;

}  // namespace dsp
