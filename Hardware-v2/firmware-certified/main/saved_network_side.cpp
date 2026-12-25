// uses-cert: stamp-file GOLD C0FB-06BC-10AB-1678
/// @file
/// Construction of the choice among the saved networks.

#include "saved_network_side.hpp"

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD ECA4-8ECE-47C9-6CB2
SavedNetworkSide::SavedNetworkSide(const WifiWorkParts& parts)
    : radio(parts.shared.done),
      scanner(radio, parts.shared.turn),
      quiet(parts.roaming.update),
      scan({parts.maintenance.stores.credentials, scanner, quiet})
{
    parts.link.station.follow(scan);
}

}  // namespace firmware
