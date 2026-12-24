// uses-cert: stamp-file GOLD 4D62-78C2-502D-EC2A
/// @file
/// Values of the list of networks offered by the setup page.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace setup_ap {

/// Most networks the page is given, the strongest ones.
constexpr std::size_t kMaxListedNetworks = 20;

/// Longest scan, whatever the route allows: the measured one takes 3 s with
/// the access point on, and the route gives 10 s.
constexpr core::Delay<core::ms> kScanTimeLimit{6000};

}  // namespace setup_ap
