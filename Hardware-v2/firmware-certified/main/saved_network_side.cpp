// uses-cert: stamp-file GOLD BB71-D480-736E-DE89
/// @file
/// Construction of the choice among the saved networks.

#include "saved_network_side.hpp"

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD AD6F-9823-DE34-BF00
SavedNetworkSide::SavedNetworkSide(const WifiWorkParts& parts,
                                   const boot::ILinkedNetwork& link)
    : radio(parts.shared.done),
      scanner(radio, parts.shared.turn),
      quiet(parts.roaming.update),
      scan({parts.maintenance.stores.credentials, scanner, quiet}),
      adoption({parts.link.station, parts.link.station.joined(), link,
                {parts.maintenance.stores.wifi,
                 parts.maintenance.stores.wifi},
                parts.persistence.credentials,
                parts.maintenance.stores.revisions, parts.roaming.status})
{
    parts.link.station.follow(scan);
}

}  // namespace firmware
