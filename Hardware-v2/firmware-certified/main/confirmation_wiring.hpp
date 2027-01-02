// uses-cert: stamp-file GOLD 8D9B-BD75-8F74-F143
/// @file
/// Composition of the confirmation of the running image: its gate, the
/// analog evidence, the site consent and the trial progress.
#pragma once

#include "analog_views/analog_gate_view.hpp"
#include "boot/analog_on_window.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/confirm_section.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot/ram_confirm_consent.hpp"
#ifdef DIGIRADIO_TRIAL_BLE
#include "boot/withheld_confirm_consent.hpp"
#endif
#include "boot/reject_restart.hpp"
#include "boot/site_consent_hook.hpp"
#include "boot/stability_record.hpp"
#include "boot_shell/idf_boot_state_query.hpp"
#include "boot_shell/idf_image_digest.hpp"
#include "boot_shell/nvs_reject_restart_note.hpp"
#include "composition/late_restart_quiet.hpp"
#include "core/monotonic_clock.hpp"
#include "diag_api/board_trial_progress.hpp"
#include "site_reading.hpp"

namespace firmware {

struct StorageSeams;

/// The one restart of a trial image whose rejection failed: its mute and
/// analog off, its note in NVS and the decision over them.
// uses-cert: stamp GOLD DAF6-7B8C-4C6C-80A5
struct RejectFallback {
    /// Mute, attached once the services exist, and the analog gate.
    composition::LateRestartQuiet quiet;
    /// Note of the restart in the boot guard's namespace.
    boot_shell::NvsRejectRestartNote note;
    /// The decision, taken by the confirm task.
    boot::RejectRestart restart;
};

/// State of the running image, the progress of its confirmation and the
/// stable boot write, which the confirm task shares with the consent route
/// and the health card.
// uses-cert: stamp GOLD ED90-801D-6059-2423
struct ConsentGate {
    /// Read-only state of the running image.
    boot_shell::IdfBootStateQuery image;
    /// Readiness published by the confirm task.
    boot::ConfirmProgress progress{image};
    /// Write that marks the boot as stable.
    boot::StabilityRecord stability{};
    /// Continuous analog-on time of this boot.
    boot::AnalogOnWindow window{};
    /// Digest appended to the running image, what the site is asked about.
    boot_shell::IdfImageDigest digest{};
    /// Approval of the release site, its cell read by the confirm task.
    SiteReading site;
    /// Restart after a failed rejection.
    RejectFallback fallback;
};

/// What the confirmation of the image waits for, and how it is shown and
/// given: the analog-on window, the consent, its route, the site, the health
/// member and the trial progress of the version route.
// uses-cert: stamp GOLD 0A05-38DD-5B78-A60A
struct Confirmation {
    /// Builds the confirmation over the storage seams, the board clock and
    /// the analog gate.
    Confirmation(StorageSeams& storage, const core::IMonotonicClock& clock,
                 platform::AnalogGate& analogGate);

#ifdef DIGIRADIO_TRIAL_BLE
    /// Trial image: a consent never given, so the image never confirms.
    boot::WithheldConfirmConsent consent;
#else
    /// Consent of this boot, kept in RAM only.
    boot::RamConfirmConsent consent;
#endif
    /// Analog view of the gate: on only while the analog pins may be used.
    analog_views::AnalogGateView analog;
    /// Image state and progress of the confirmation.
    ConsentGate gate;
    /// Consent from the release site, asked until its yes.
    boot::SiteConsentHook siteHook;
    /// The "confirm" member of the health card.
    boot::ConfirmSection section;
    /// Route that gives and takes back the consent.
    boot::ConsentEndpoint endpoint;
    /// Trial progress, for the version route of the API.
    diag::BoardTrialProgress trial;
};

}  // namespace firmware
