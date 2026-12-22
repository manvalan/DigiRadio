// uses-cert: stamp-file GOLD D846-17B9-85AE-C56E
/// @file
/// Identity, size and period of the services task. Values only.
#pragma once

#include <cstdint>

#include "boot/heartbeat_monitor.hpp"
#include "core/quantity.hpp"

namespace firmware {

/// Identity under which the services task beats.
constexpr boot::TaskId kServicesTaskId = boot::TaskId::Services;

/// Name of the services task in the logs.
constexpr char kServicesTaskName[] = "services";

/// Stack of the services task, in words of the target: it also selects the
/// source, tunes the saved station and writes the saved state.
constexpr std::uint32_t kServicesTaskStackWords = 8192;

/// Priority of the services task, below the Wi-Fi one.
constexpr std::uint32_t kServicesTaskPriority = 4;

/// Wait between two periods: short, so that the alert line is sampled often;
/// the power monitor reads the chips at its own pace.
constexpr core::Delay<core::ms> kServicesPeriod{100};

/// Wait between two attempts of the announcement on the local network: the
/// first comes at once, the others while the network is not up yet.
constexpr core::Delay<core::ms> kMdnsRetryPeriod{5000};

/// Detail of the DSP check when the embedded program does not parse.
constexpr char kDspBadProgramDetail[] = "bad_program";

}  // namespace firmware
