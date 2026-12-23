// uses-cert: stamp-file GOLD 56CD-7436-D132-4BA1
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
// uses-cert: stamp GOLD 65A0-FCBF-85C1-12BE
Confirmation::Confirmation(StorageSeams& storage,
                           const core::IMonotonicClock& clock,
                           const platform::AnalogGate& analogGate)
    : analog(analogGate, clock),
      gate{.image = boot_shell::IdfBootStateQuery{storage.ota},
           .site = SiteReading{clock}},
      siteHook(boot::SiteConsentParts{gate.site.approval, consent,
                                      gate.progress, gate.digest}),
      section(boot::ConfirmReadings{gate.window, consent, gate.stability,
                                    siteHook},
              clock),
      endpoint(consent, gate.progress),
      trial(gate.window, gate.progress, clock)
{
}

}  // namespace firmware
