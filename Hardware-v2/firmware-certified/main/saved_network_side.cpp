// uses-cert: stamp-file GOLD 959A-E749-EC38-059D
/// @file
/// Construction of the choice among the saved networks.

#include "saved_network_side.hpp"

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD FDCF-E95D-AF81-B905
SavedNetworkSide::SavedNetworkSide(const WifiWorkParts& parts,
                                   const boot::ILinkedNetwork& link)
    : radio(parts.shared.done),
      scanner(radio, parts.shared.turn),
      quiet(parts.roaming.update),
      scan({parts.maintenance.stores.credentials, scanner, quiet}),
      report({parts.link.station, parts.link.station.joined(), link,
              parts.maintenance.stores.production.store,
              parts.persistence.credentials,
              parts.roaming.status})
{
    parts.link.station.follow(scan);
}

}  // namespace firmware
