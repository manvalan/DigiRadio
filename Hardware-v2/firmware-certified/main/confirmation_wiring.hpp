// uses-cert: stamp-file GOLD 578E-9777-A580-7CCB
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
#include "boot/site_consent_hook.hpp"
#include "boot/stability_record.hpp"
#include "boot_shell/idf_boot_state_query.hpp"
#include "boot_shell/idf_image_digest.hpp"
#include "core/monotonic_clock.hpp"
#include "diag_api/board_trial_progress.hpp"
#include "site_reading.hpp"

namespace firmware {

struct StorageSeams;

/// State of the running image, the progress of its confirmation and the
/// stable boot write, which the confirm task shares with the consent route
/// and the health card.
// uses-cert: stamp GOLD C293-1981-8FC2-5DDD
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
};

/// What the confirmation of the image waits for, and how it is shown and
/// given: the analog-on window, the consent, its route, the site, the health
/// member and the trial progress of the version route.
// uses-cert: stamp GOLD 45AE-B55D-BE80-1DC7
struct Confirmation {
    /// Builds the confirmation over the storage seams, the board clock and
    /// the analog gate.
    Confirmation(StorageSeams& storage, const core::IMonotonicClock& clock,
                 const platform::AnalogGate& analogGate);

    /// Consent of this boot, kept in RAM only.
    boot::RamConfirmConsent consent;
    /// Analog view of the gate: on only while the analog pins may be used.
    analog_views::AnalogGateView analog;
    /// Image state and progress of the confirmation.
    ConsentGate gate;
    /// Consent from the release site, asked once per boot.
    boot::SiteConsentHook siteHook;
    /// The "confirm" member of the health card.
    boot::ConfirmSection section;
    /// Route that gives and takes back the consent.
    boot::ConsentEndpoint endpoint;
    /// Trial progress, for the version route of the API.
    diag::BoardTrialProgress trial;
};

}  // namespace firmware
