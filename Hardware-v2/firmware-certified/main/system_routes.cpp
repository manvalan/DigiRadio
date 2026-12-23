// uses-cert: stamp-file GOLD 14D3-0534-0724-3942
/// @file
/// Construction of the system routes of the API.
#include "wiring.hpp"

#include "composition/composed_routes.hpp"

namespace firmware {

/// The image is read through the OTA seam, which also gives its state.
// uses-cert: stamp GOLD 27F5-1757-03AD-EE18
VersionSources::VersionSources(const ServicesParts& parts,
                               const SystemSources& start)
    : image(boot_shell::RunningImageSources{
          release, start.confirmation.gate.digest, parts.storage.ota,
          parts.storage.ota}),
      station(parts.link.station),
      features(composition::kComposedRouteGroups)
{
}

/// The trial and the site answer are those of the confirmation.
// uses-cert: stamp GOLD E3F8-1EAE-D822-C1A8
VersionRoute::VersionRoute(const ServicesParts& parts,
                           const SystemSources& start,
                           const api::ICommandGate& gate)
    : sources(parts, start),
      endpoint(api::VersionPorts{sources.image, sources.station, gate,
                                 sources.safeAp, start.confirmation.trial,
                                 start.confirmation.gate.site.approval,
                                 sources.features})
{
}

/// Both adapters refuse while a firmware update is being received.
// uses-cert: stamp GOLD 8550-CA36-9813-1AC9
WifiRoutes::WifiRoutes(const SystemSources& start,
                       const api::ICommandGate& gate)
    : setup(start.sink, start.update),
      provision(setup, gate),
      reset(setup, gate),
      networks(driver, start.update),
      scan(networks, gate)
{
}

/// Every route that changes state goes through the command gate.
// uses-cert: stamp GOLD 31C0-EC2A-1F97-478A
SystemRoutes::SystemRoutes(const ServicesParts& parts,
                           const SystemSources& start,
                           const api::ICommandGate& gate)
    : version(parts, start, gate),
      wifi(start, gate),
      safe(start.recovery, gate)
{
}

}  // namespace firmware
