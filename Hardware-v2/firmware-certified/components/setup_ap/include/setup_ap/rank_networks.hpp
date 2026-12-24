// uses-cert: stamp-file GOLD DBE0-7993-C85A-8282
/// @file
/// From the nodes heard to the networks a person picks from.
#pragma once

#include <vector>

#include "api/wifi_views.hpp"

namespace setup_ap {

/// One entry for each name, the strongest node of it, strongest first;
/// hidden networks are left out and at most kMaxListedNetworks are kept.
[[nodiscard]] std::vector<api::WifiNetworkView> rankNetworks(
    std::vector<api::WifiNetworkView> heard);

}  // namespace setup_ap
