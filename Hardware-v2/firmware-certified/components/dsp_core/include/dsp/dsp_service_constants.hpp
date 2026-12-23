// uses-cert: stamp-file GOLD E55A-F0C2-4F93-68AB
/// @file
/// Health texts and times of the DSP service. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <chrono>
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

/// Health text of DspState::Maintenance.
constexpr std::string_view kStateMaintenanceToken = "eeprom";

/// The health texts, in the order of DspState.
constexpr std::array kStateTokens{kStateAnalogOffToken, kStateBootingToken,
    kStateLoadingToken, kStateRunningToken, kStateFailedToken,
    kStateMaintenanceToken};

/// Suggested time between two steps of the service. It must stay below the
/// settle time of the analog supply, so that no off-and-on goes unseen.
constexpr std::chrono::milliseconds kDspServicePeriod{50};

/// Time between two reads of the status of a core that runs.
constexpr std::chrono::milliseconds kCoreCheckPeriod{500};

/// Reads in a row that do not say running before the core is lost.
constexpr std::uint8_t kCoreCheckStrikes = 3;

/// Age from which a published status no longer proves a running core.
constexpr std::chrono::milliseconds kSnapshotStale{2000};

/// Waits before the retries of a stereo or bass level that was not written,
/// one for each retry: after the last one the level is left alone until the
/// next download or command.
constexpr std::array kEnhanceRetryWaits{
    kDspServicePeriod, kDspServicePeriod * 2, kDspServicePeriod * 4};

}  // namespace dsp
