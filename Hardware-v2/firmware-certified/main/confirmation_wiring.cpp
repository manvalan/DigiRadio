// uses-cert: stamp-file GOLD 9211-1F51-4D92-01BD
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
// uses-cert: stamp GOLD C087-CFDB-D2EE-3350
Confirmation::Confirmation(StorageSeams& storage,
                           const core::IMonotonicClock& clock,
                           platform::AnalogGate& analogGate)
    : analog(analogGate, clock),
      gate{.image = boot_shell::IdfBootStateQuery{storage.ota},
           .site = SiteReading{clock, gate.digest},
           .fallback =
               {.quiet = composition::LateRestartQuiet{analogGate},
                .note = boot_shell::NvsRejectRestartNote{storage.nvs,
                                                         storage.app},
                .restart = boot::RejectRestart{boot::RejectRestartParts{
                    gate.image, gate.fallback.quiet, gate.fallback.note}}}},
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
