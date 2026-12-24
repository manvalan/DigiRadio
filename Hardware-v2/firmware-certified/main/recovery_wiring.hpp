// uses-cert: stamp-file GOLD AC51-5E5D-08FD-1F37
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
// uses-cert: stamp GOLD 54EF-80F5-40BE-E81E
struct RecoveryViews {
    /// The two slots.
    boot::ISlotTable& slots;
    /// Tells whether a restart has been asked for.
    const boot::IBootControl& control;
    /// Who writes the other slot, shared with the upload.
    recovery_shell::SlotClaim& claim;
    /// Where the health card reads the installation.
    boot::InstallStatusCell& status;
};

/// The other slot, its old image and the hashers.
// uses-cert: stamp GOLD A611-DFB3-011A-875B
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
// uses-cert: stamp GOLD 3F7E-9EFA-69C9-0618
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
// uses-cert: stamp GOLD 654B-1FEC-A6ED-971B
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
// uses-cert: stamp GOLD DFEE-3E3E-6852-F444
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
// uses-cert: stamp GOLD 0C78-A6F7-B09B-9641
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
