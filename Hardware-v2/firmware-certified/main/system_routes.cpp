// uses-cert: stamp-file GOLD 0D79-AD4D-27C7-EC54
/// @file
/// Construction of the system routes of the API.
#include "wiring.hpp"

#include "composition/composed_routes.hpp"

namespace firmware {

/// The image is read through the OTA seam, which also gives its state.
// uses-cert: stamp GOLD B01B-412A-C716-DBE4
VersionSources::VersionSources(const ServicesParts& parts,
                               const SystemSources& start)
    : image(boot_shell::RunningImageSources{
          release, start.confirmation.gate.digest, parts.storage.ota,
          parts.storage.ota}),
      station(parts.link.station),
      safeNetwork(start.safeCopy),
      features(composition::kComposedRouteGroups)
{
}

/// The trial and the site answer are those of the confirmation.
// uses-cert: stamp GOLD 10D5-E5B5-C566-0A9D
VersionRoute::VersionRoute(const ServicesParts& parts,
                           const SystemSources& start,
                           const api::ICommandGate& gate)
    : sources(parts, start),
      endpoint(api::VersionPorts{sources.image, sources.station, gate,
                                 sources.safeAp, start.confirmation.trial,
                                 {start.confirmation.gate.site.job,
                                  sources.safeNetwork},
                                 sources.features})
{
}

/// Both adapters refuse while the flash is busy.
// uses-cert: stamp GOLD D37A-CE11-86A7-9F92
WifiRoutes::WifiRoutes(const SystemSources& start,
                       const api::ICommandGate& gate)
    : setup(start.sink, start.update),
      provision(setup, gate),
      reset(setup, gate),
      radio(start.sharedScan.done),
      scanner(radio, start.sharedScan.turn),
      networks(scanner, start.update),
      scan(networks, gate)
{
}

/// The other pages are fixed: only the root one needs the state.
// uses-cert: stamp GOLD 5133-5534-CCB2-B89E
PageRoutes::PageRoutes(const setup_ap::ApStateCell& apState) noexcept
    : ap(apState)
{
}

/// Every route that changes state goes through the command gate.
// uses-cert: stamp GOLD 22FC-BBA8-224C-AE80
SystemRoutes::SystemRoutes(const ServicesParts& parts,
                           const SystemSources& start,
                           const api::ICommandGate& gate)
    : version(parts, start, gate),
      wifi(start, gate),
      safe(start.recovery, gate),
      pages(start.apState)
{
}

}  // namespace firmware
