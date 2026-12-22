// uses-cert: stamp-file GOLD 692A-7F2B-D9F4-7E5B
/// @file
/// Values of the network time.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace svc_shell {

/// The fixed time servers, asked in this order after the one of the home
/// network: the public servers of INRiM (decision of the Architect).
inline constexpr char kNtpPrimary[] = "ntp1.inrim.it";
inline constexpr char kNtpSecondary[] = "ntp2.inrim.it";
inline constexpr std::size_t kNtpFixedServers = 2;

/// Places of the list left, before the fixed ones, to the DHCP server.
inline constexpr std::size_t kNtpDhcpSlots = 1;

/// Bytes of the longest DNS name.
inline constexpr std::size_t kNtpNameMaxBytes = 253;

/// How often the services cycle runs the work of the clock.
inline constexpr core::Delay<core::ms> kClockPeriod{1000};

}  // namespace svc_shell
