// uses-cert: stamp-file GOLD C207-06CC-B130-9F3B
/// @file
/// Construction of the confirmation of the running image.
#include "wiring.hpp"

#include "api/release_constants.hpp"
#include "firmware_constants.hpp"

namespace firmware {

/// The manifest must be of this board and of this project.
// uses-cert: stamp GOLD 6EE1-9431-C793-57B3
SiteReading::SiteReading(const core::IMonotonicClock& clock)
    : fetch(boot_shell::SiteFetchParts{http, clock, kTestSiteUrl}),
      approval(fetch, api::ExpectedRelease{
                          api::BoardModel::DigiRadioV2,
                          *api::ProjectName::make(api::kReleaseProjectName)})
{
}

/// The consent is in RAM and starts Withheld at every boot; the route and
/// the release site give it, the health member reads it.
// uses-cert: stamp GOLD 4D99-162F-25C6-63B8
Confirmation::Confirmation(StorageSeams& storage,
                           const core::IMonotonicClock& clock,
                           const platform::AnalogGate& analogGate)
    : analog(analogGate, clock),
      gate{.image = boot_shell::IdfBootStateQuery{storage.ota},
           .site = SiteReading{clock}},
      siteHook(boot::SiteConsentParts{gate.site.approval, consent,
                                      gate.progress, gate.digest}),
      section(boot::ConfirmReadings{gate.window, consent, gate.stability,
                                    siteHook, gate.progress},
              clock),
      endpoint(consent, gate.progress),
      trial(gate.window, gate.progress, clock)
{
}

}  // namespace firmware
