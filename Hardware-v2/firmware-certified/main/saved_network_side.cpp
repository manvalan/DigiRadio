// uses-cert: stamp-file GOLD 34C0-406C-D3C8-C166
/// @file
/// Construction of the choice among the saved networks.

#include "saved_network_side.hpp"

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD C1C2-69D4-71A5-C2E4
SavedNetworkSide::SavedNetworkSide(const WifiWorkParts& parts,
                                   const boot::ILinkedNetwork& link)
    : radio(parts.shared.done),
      scanner(radio, parts.shared.turn),
      quiet(parts.roaming.update),
      scan({parts.maintenance.stores.credentials, scanner, quiet}),
      report({parts.link.station, parts.link.station.joined(), link,
              parts.maintenance.stores.wifi, parts.persistence.credentials,
              parts.roaming.status})
{
    parts.link.station.follow(scan);
}

}  // namespace firmware
