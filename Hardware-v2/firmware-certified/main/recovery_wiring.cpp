// uses-cert: stamp-file GOLD 462F-4688-BA54-4681
/// @file
/// Construction of the installer of the recovery image.
#include "wiring.hpp"

#include "api/release_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"

namespace firmware {

/// The slot is read through the OTA seam and changed through its own.
// uses-cert: stamp GOLD 5F72-B097-F8BA-B11D
RecoveryFlash::RecoveryFlash(const boot_shell::IEspOtaApi& ota) noexcept
    : slot(recovery_shell::SlotFlashParts{ota, api, hash})
{
}

/// The manifest must be of this board and of this project, as for the
/// approval of the running image.
// uses-cert: stamp GOLD 8310-58A4-CA9A-4813
RecoveryDownload::RecoveryDownload(const core::IMonotonicClock& clock,
                                   const api::ISiteFetch& site)
    : source(recovery_shell::ImageFetchParts{http, heap, clock}),
      offer(site, api::ExpectedRelease{
                      api::BoardModel::DigiRadioV2,
                      *api::ProjectName::make(api::kReleaseProjectName)})
{
}

// uses-cert: stamp GOLD 7FE6-412E-5CC5-2F41
RecoveryState::RecoveryState(boot_shell::IEspNvsApi& nvs,
                             platform::AnalogGate& gate,
                             recovery_shell::SlotClaim& claim) noexcept
    : blobs(nvs, boot_shell::kRecoveryInstallNamespace), lock(gate, claim)
{
}

// uses-cert: stamp GOLD 86F2-21DF-700F-FE0F
RecoverySchedule::RecoverySchedule(
    const recovery_shell::RecoveryPeriodicParts& parts) noexcept
    : periodic(parts),
      paced(periodic, recovery_shell::kRecoveryPollPeriod)
{
}

/// The job takes every port of the installer; none of them is a boot
/// control that could change which slot starts.
// uses-cert: stamp GOLD 97B1-6214-9BE9-9CE3
RecoverySide::RecoverySide(const ServicesParts& parts,
                           const ServicesViews& views,
                           net_shell::IJobSlot& worker)
    : flash(parts.storage.ota),
      download(parts.link.clock, views.system.confirmation.gate.site.fetch),
      state(parts.storage.nvs, parts.platform.gate, views.recovery.claim),
      facts({views.system.confirmation.gate.image, parts.link.station,
             views.recovery.control, views.power, parts.platform.gate,
             state.lock}),
      report(views.recovery.status),
      job({download.offer,
           {facts, views.recovery.slots, state.record, download.source,
            {flash.slot, flash.backup}, flash.sha, parts.link.clock},
           state.lock, parts.link.delay, report}),
      schedule({facts, worker, job})
{
}

}  // namespace firmware
