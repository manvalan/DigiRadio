// uses-cert: stamp-file GOLD EF62-7AD8-7E44-2D0E
/// @file
/// Construction of the choice among the saved networks.

#include "saved_network_side.hpp"

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD AD94-4504-3151-0257
SavedNetworkSide::SavedNetworkSide(const WifiWorkParts& parts,
                                   const boot::ILinkedNetwork& link)
    : radio(parts.shared.done),
      scanner(radio, parts.shared.turn),
      quiet(parts.roaming.guard.busy),
      scan({parts.maintenance.stores.credentials, scanner, quiet}),
      report({parts.link.station, parts.link.station.joined(), link,
              parts.maintenance.stores.production.store,
              parts.persistence.credentials,
              parts.roaming.status})
{
    parts.link.station.follow(scan);
}

}  // namespace firmware
