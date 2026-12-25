// uses-cert: stamp-file GOLD B640-DEE0-27F6-330F
/// @file
/// Composition of the installer of the recovery image.
#pragma once

#include "api/site_recovery.hpp"
#include "boot/periodic_compose.hpp"
#include "boot_shell/idf_site_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "net_shell/background_job.hpp"
#include "recovery_shell/board_install_facts.hpp"
#include "recovery_shell/esp_sha256.hpp"
#include "recovery_shell/health_install_report.hpp"
#include "recovery_shell/https_image_fetch.hpp"
#include "recovery_shell/idf_hash_api.hpp"
#include "recovery_shell/idf_heap_api.hpp"
#include "recovery_shell/idf_recovery_flash_api.hpp"
#include "recovery_shell/idf_slot_flash.hpp"
#include "recovery_shell/nvs_install_record.hpp"
#include "recovery_shell/psram_backup.hpp"
#include "recovery_shell/recovery_job.hpp"
#include "recovery_shell/recovery_periodic.hpp"

namespace firmware {

struct ServicesParts;
struct ServicesViews;

/// What the installer takes of the start besides the parts of the services;
/// all of it outlives the installer.
// uses-cert: stamp GOLD 0217-14A7-2D0B-7CB7
struct RecoveryViews {
    /// The two slots.
    boot::ISlotTable& slots;
    /// Tells whether a restart has been asked for.
    const boot::IBootControl& control;
    /// Who writes the other slot, shared with the upload.
    recovery_shell::SlotClaim& claim;
    /// Where the health card reads the installation.
    boot::InstallStatusCell& status;
    /// Who has the safe slot, shared with the ways into it.
    boot::SafeSlotArbiter& safeSlot;
};

/// The other slot, its old image and the hashers.
// uses-cert: stamp GOLD D193-98AB-6475-793D
struct RecoveryFlash {
    /// Builds them over the OTA seam.
    explicit RecoveryFlash(const boot_shell::IEspOtaApi& ota) noexcept;

    /// The calls that change the slot.
    recovery_shell::IdfRecoveryFlashApi api;
    /// SHA-256 of the chip.
    recovery_shell::IdfHashApi hash;
    /// The slot that does not run.
    recovery_shell::IdfSlotFlash slot;
    /// The hasher of the download.
    recovery_shell::EspSha256 sha{hash};
    /// PSRAM of the copy.
    recovery_shell::IdfHeapApi heap;
    /// The old image of the slot, kept before the first erase.
    recovery_shell::PsramBackup backup{heap};
};

/// What is read from the site.
// uses-cert: stamp GOLD 9755-6AF9-DDA6-3785
struct RecoveryDownload {
    /// Builds them over the clock and the reader of the manifest.
    RecoveryDownload(const core::IMonotonicClock& clock,
                     const api::ISiteFetch& site);

    /// HTTPS client of the image, apart from the one of the manifest.
    boot_shell::IdfSiteApi http;
    /// PSRAM.
    recovery_shell::IdfHeapApi heap;
    /// The download.
    recovery_shell::HttpsImageFetch source;
    /// The "recovery" entry of the manifest.
    api::SiteRecovery offer;
};

/// What the installer keeps: its record and its lock.
// uses-cert: stamp GOLD 758E-5A6C-854E-9F01
struct RecoveryState {
    /// Builds them; reads and writes nothing.
    RecoveryState(boot_shell::IEspNvsApi& nvs, platform::AnalogGate& gate,
                  recovery_shell::SlotClaim& claim) noexcept;

    /// The namespace of the installer.
    boot_shell::NvsBlobStore blobs;
    /// The record.
    recovery_shell::NvsInstallRecord record{blobs};
    /// Held while the flash may be touched.
    recovery_shell::InstallLock lock;
};

/// The visit of the installer and when it is submitted.
// uses-cert: stamp GOLD 0416-10BA-3D99-2B64
struct RecoverySchedule {
    /// Builds it over the facts, the slot of the worker and the visit.
    explicit RecoverySchedule(
        const recovery_shell::RecoveryPeriodicParts& parts) noexcept;

    /// Submits the visit when the board may install.
    recovery_shell::RecoveryPeriodic periodic;
    /// Looks at the board only now and then.
    boot::ThrottledPeriodic paced;
};

/// The installer: its ports, the job of the long worker and its schedule.
// uses-cert: stamp GOLD 667B-8093-08C5-890F
struct RecoverySide {
    /// Builds it; reads, writes and submits nothing.
    RecoverySide(const ServicesParts& parts, const ServicesViews& views,
                 net_shell::IJobSlot& worker);

    /// The slot.
    RecoveryFlash flash;
    /// The site.
    RecoveryDownload download;
    /// Record and lock.
    RecoveryState state;
    /// The board as the installer judges it.
    recovery_shell::BoardInstallFacts facts;
    /// Writes the health card.
    recovery_shell::HealthInstallReport report;
    /// One visit, on the long worker.
    recovery_shell::RecoveryJob job;
    /// When the visit is submitted.
    RecoverySchedule schedule;
};

}  // namespace firmware
