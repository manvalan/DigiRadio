// uses-cert: stamp-file GOLD 1D7A-E106-A8C3-DBD2
/// @file
/// Composition of the confirmation of the running image: its gate, the
/// analog evidence, the site consent and the trial progress.
#pragma once

#include "boot/analog_on_window.hpp"
#include "boot/analog_view.hpp"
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
// uses-cert: stamp GOLD 770F-E849-0D0C-E786
struct ConsentGate {
    /// Read-only state of the running image.
    boot_shell::IdfBootStateQuery image;
    /// Readiness published by the confirm task.
    boot::ConfirmProgress progress{image};
    /// Write that marks the boot as stable.
    boot::StabilityRecord stability{};
    /// Approval of the release site, read by the confirm task.
    SiteReading site;
    /// Digest appended to the running image, what the site is asked about.
    boot_shell::IdfImageDigest digest{};
};

/// What the confirmation knows of the analog domain.
// uses-cert: stamp GOLD 02D5-1C73-987A-AE29
struct AnalogEvidence {
    /// Analog view: the domain is not composed yet, so it is always off and
    /// nothing is confirmed until the gate's view replaces it.
    boot::NoAnalogView view;
    /// Continuous analog-on time of this boot.
    boot::AnalogOnWindow window;
};

/// What the confirmation of the image waits for, and how it is shown and
/// given: the analog-on window, the consent, its route, the site, the health
/// member and the trial progress of the version route.
// uses-cert: stamp GOLD 40F8-BD0B-FC22-8D4B
struct Confirmation {
    /// Builds the confirmation over the storage seams and the board clock.
    Confirmation(StorageSeams& storage, const core::IMonotonicClock& clock);

    /// Consent of this boot, kept in RAM only.
    boot::RamConfirmConsent consent;
    /// Analog view and the time it has been on.
    AnalogEvidence analog;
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
