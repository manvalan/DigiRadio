// uses-cert: stamp-file GOLD 0F92-52A0-264E-C4DD
/// @file
/// Construction of the system routes of the API.
#include "wiring.hpp"

#include "composition/composed_routes.hpp"

namespace firmware {

/// The image is read through the OTA seam, which also gives its state.
// uses-cert: stamp GOLD 2400-CB50-9E6C-1469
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
// uses-cert: stamp GOLD D7AB-3A14-9449-4D10
VersionRoute::VersionRoute(const ServicesParts& parts,
                           const SystemSources& start,
                           const api::ICommandGate& gate)
    : sources(parts, start),
      endpoint(api::VersionPorts{{sources.image, slots.states,
                                  slots.original},
                                 sources.station, gate,
                                 sources.safeAp, start.confirmation.trial,
                                 {start.confirmation.gate.site.job,
                                  sources.safeNetwork},
                                 sources.features})
{
}

/// Both adapters refuse while a firmware update is being received.
// uses-cert: stamp GOLD 2594-C29F-C04D-7CA3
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
// uses-cert: stamp GOLD 1B5A-8F3E-4688-2E77
PageRoutes::PageRoutes(const setup_ap::ApStateCell& apState) noexcept
    : ap(apState)
{
}

/// Every route that changes state goes through the command gate.
// uses-cert: stamp GOLD 7BFB-C78F-C88D-9D00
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
