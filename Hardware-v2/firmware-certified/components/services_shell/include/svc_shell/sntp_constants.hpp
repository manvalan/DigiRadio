// uses-cert: stamp-file GOLD 8BD8-BC29-CA49-0155
/// @file
/// Values of the network time.
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace svc_shell {

/// The time server. PLACEHOLDER: the reserved name below never resolves,
/// so the clock stays not synchronized. The owner of the product has to give
/// the real name: the NTP Pool forbids its generic names in a device and
/// asks for a vendor zone.
inline constexpr char kNtpServer[] = "vendor-zone.invalid";

/// How often the services cycle runs the work of the clock.
inline constexpr core::Delay<core::ms> kClockPeriod{1000};

}  // namespace svc_shell
