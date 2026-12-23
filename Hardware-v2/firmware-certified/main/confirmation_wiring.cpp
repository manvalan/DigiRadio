// uses-cert: stamp-file GOLD D252-AC59-BFBB-2794
/// @file
/// Construction of the confirmation of the running image.
#include "wiring.hpp"

#include "api/release_constants.hpp"
#include "firmware_constants.hpp"

namespace firmware {

/// The manifest must be of this board and of this project.
// uses-cert: stamp GOLD C5AF-FD4E-69EC-0DB6
SiteReading::SiteReading(const core::IMonotonicClock& clock,
                         const boot::IRunningImage& image)
    : fetch(boot_shell::SiteFetchParts{http, clock, kTestSiteUrl}),
      approval(fetch, api::ExpectedRelease{
                          api::BoardModel::DigiRadioV2,
                          *api::ProjectName::make(api::kReleaseProjectName)}),
      job(approval, image)
{
}

/// The consent is in RAM and starts Withheld at every boot; the route and
/// the release site give it, the health member reads it.
// uses-cert: stamp GOLD D5CB-2EB6-24ED-6A80
Confirmation::Confirmation(StorageSeams& storage,
                           const core::IMonotonicClock& clock,
                           const platform::AnalogGate& analogGate)
    : analog(analogGate, clock),
      gate{.image = boot_shell::IdfBootStateQuery{storage.ota},
           .site = SiteReading{clock, gate.digest}},
      siteHook(boot::SiteConsentParts{gate.site.job, consent,
                                      gate.progress, gate.digest}),
      section(boot::ConfirmReadings{gate.window, consent, gate.stability,
                                    siteHook, gate.progress},
              clock),
      endpoint(consent, gate.progress),
      trial(gate.window, gate.progress, clock)
{
}

}  // namespace firmware
