// uses-cert: stamp-file GOLD C179-E11D-F02E-903B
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

/// Stack of the services task, in words of the target.
constexpr std::uint32_t kServicesTaskStackWords = 4096;

/// Priority of the services task, below the Wi-Fi one.
constexpr std::uint32_t kServicesTaskPriority = 4;

/// Wait between two periods: short, so that the alert line is sampled often;
/// the power monitor reads the chips at its own pace.
constexpr core::Delay<core::ms> kServicesPeriod{100};

}  // namespace firmware
