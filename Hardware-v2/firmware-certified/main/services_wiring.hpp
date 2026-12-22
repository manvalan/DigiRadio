// uses-cert: stamp-file GOLD 9F21-2747-6CD6-C424
/// @file
/// Composition of the services (chapter 10): their stores, the source
/// selector with its wait after the mute, the resume of the saved playback
/// state and the works of the services loop. Plain C++: it asks the board
/// only for ports, and building it touches no hardware and writes nothing.
#pragma once

#include <atomic>
#include <expected>
#include <optional>

#include "api/tuner_control.hpp"
#include "boot/delay.hpp"
#include "boot/group_health_section.hpp"
#include "boot/periodic_compose.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "compose/analog_cycle_view.hpp"
#include "compose/chosen_volume_view.hpp"
#include "compose/playback_health.hpp"
#include "compose/playback_write_job.hpp"
#include "compose/resume_job.hpp"
#include "compose/selector_resume.hpp"
#include "compose/services_boot.hpp"
#include "compose/source_health.hpp"
#include "compose/source_sync_job.hpp"
#include "compose/standby_ledger.hpp"
#include "compose/station_load_watch.hpp"
#include "compose/stations_health.hpp"
#include "svc/playback_resume.hpp"
#include "svc/source_selector.hpp"
#include "svc/station_migration.hpp"
#include "svc/tune_target_port.hpp"
#include "svc_shell/locked_playback_memory.hpp"
#include "svc_shell/locked_station_store.hpp"
#include "svc_shell/nvs_legacy_stations.hpp"
#include "svc_shell/nvs_services_store.hpp"
#include "svc_shell/station_reloader.hpp"

namespace firmware {

/// What the services are built over.
// uses-cert: stamp GOLD E0F6-31F3-30A2-2821
struct ServicesSideParts {
    /// NVS seam; the services write only in their own namespace.
    boot_shell::IEspNvsApi& nvs;
    /// The analog state, only asked.
    const svc::IAnalogStatus& analog;
    /// Source selector of the DSP.
    svc::ISourceRoute& route;
    /// Source mute of the DSP.
    svc::IMute& mute;
    /// Volume of the DSP.
    svc::IVolume& volume;
    /// The tuner; it may answer Unavailable until the radio exists.
    api::ITunerControl& tuner;
    /// Delay of the calling task.
    boot::IDelay& delay;
};

/// The wait of the selector after the mute, on the delay of the board.
// uses-cert: stamp GOLD 7864-D79E-C47F-678C
class SourceWait final : public svc::IWait {
public:
    /// The delay must outlive the wait.
    // uses-cert: stamp GOLD 9EF3-3767-0167-BC12
    explicit SourceWait(boot::IDelay& delay) noexcept : delay_(delay) {}

    /// Blocks the calling task for the given time.
    void wait(core::Delay<core::ms> time) override;

private:
    boot::IDelay& delay_;
};

/// The saved station tuned through the tuner port of the radio: the band,
/// then the DAB programme when the target names one.
// uses-cert: stamp GOLD 9691-D6C5-3631-0A0C
class TunerTarget final : public svc::ITuneTarget {
public:
    /// The tuner must outlive the target.
    // uses-cert: stamp GOLD 92DA-9630-8F7B-960A
    explicit TunerTarget(api::ITunerControl& tuner) noexcept : tuner_(tuner)
    {
    }

    /// Blocks as long as the radio does; says why it did not tune.
    [[nodiscard]] std::expected<void, svc::TuneError> tune(
        const svc::TuneTarget& target) override;

private:
    [[nodiscard]] std::expected<void, svc::TuneError> request(
        const api::TuneRequest& asked);
    [[nodiscard]] std::expected<void, svc::TuneError> tuneDab(
        const svc::DabTarget& target);

    api::ITunerControl& tuner_;
};

/// The source profile until the sound profiles are composed: a change of
/// source writes no profile.
// uses-cert: stamp GOLD E91E-7D94-333A-8F73
class NoSourceProfile final : public svc::ISourceProfile {
public:
    /// Succeeds without writing anything.
    [[nodiscard]] std::expected<void, svc::SourceError> apply(
        svc::AudioSource source) override;
};

/// The "services" member of the health card for a card built before the
/// services: null until bound. Bound once, read from any task.
// uses-cert: stamp GOLD BD6B-ADF1-6535-14BF
class ServicesHealthBridge final : public boot::IHealthSection {
public:
    /// The section must outlive the bridge.
    void bind(const boot::IHealthSection& section) noexcept;

    /// The name of the group of the services.
    [[nodiscard]] boot::SectionName name() const override;

    /// The value of the bound section; nothing before.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    std::atomic<const boot::IHealthSection*> section_{nullptr};
};

/// The archives of the services in NVS.
// uses-cert: stamp GOLD 6310-CC39-CAD4-DB75
struct LibrarySide {
    /// Builds the archives; reads and writes nothing.
    explicit LibrarySide(boot_shell::IEspNvsApi& nvs);

    /// Blobs of the services namespace.
    svc_shell::NvsServicesStore values;
    /// Station list of the legacy firmware, only read.
    svc_shell::NvsLegacyStations legacy;
    /// The stations, safe to use from several tasks.
    svc_shell::LockedStationStore stations;
    /// Imports the legacy list once, when nothing is saved yet.
    svc::StationMigration migration;
    /// Remembers that a load has ended.
    compose::StationLoadWatch watch;
    /// Tries again a load that failed.
    svc_shell::StationReloader reloader;
    /// The saved playback state.
    svc_shell::LockedPlaybackMemory playback;
};

/// The ports of the selector and of the resume that the board does not give
/// as they are.
// uses-cert: stamp GOLD 3447-8375-CFD3-8295
struct ListeningAdapters {
    /// Builds them over the ports of the board and the saved state.
    ListeningAdapters(const ServicesSideParts& parts,
                      const svc::IPlaybackView& view) noexcept;

    /// The wait after the mute.
    SourceWait wait;
    /// The saved station on the radio.
    TunerTarget tuner;
    /// No sound profiles yet.
    NoSourceProfile profile;
    /// The saved volume, for the first route after a power-on.
    compose::ChosenVolumeView chosen;
    /// The analog power cycle.
    compose::AnalogCycleView cycle;
};

/// The source selector and the resume of the saved state.
// uses-cert: stamp GOLD D94C-B32E-83A7-0CB2
struct ListeningSide {
    /// Builds them; no command reaches the DSP nor the radio.
    ListeningSide(const ServicesSideParts& parts,
                  svc_shell::LockedPlaybackMemory& playback);

    /// Their adapters.
    ListeningAdapters adapters;
    /// Changes of source: mute, wait, volume when due, route, unmute.
    svc::SourceSelector selector;
    /// The selector as the resume sees it.
    compose::SelectorResume resumed;
    /// Volume, source and station again after each analog power-on.
    svc::PlaybackResume resume;
    /// The standby that timer and alarms will share.
    compose::StandbyLedger standby;
};

/// The works of the services loop, in their order: reloader, write, resume,
/// sync.
// uses-cert: stamp GOLD 120F-99AF-EF29-93D4
struct ServiceJobs {
    /// Builds the works and their list.
    ServiceJobs(LibrarySide& library, ListeningSide& listening);

    /// Writes the state once it is due.
    compose::PlaybackWriteJob write;
    /// Advances the resume.
    compose::ResumeJob resumeJob;
    /// Realigns the source of the DSP.
    compose::SourceSyncJob sync;
    /// The works as one, for the loop that owns them.
    boot::PeriodicList list;
};

/// The "services" section of the health card and its parts.
// uses-cert: stamp GOLD 5492-7FF9-2279-0860
struct ServicesSections {
    /// Builds the parts and the group.
    ServicesSections(const LibrarySide& library,
                     const ListeningSide& listening, const ServiceJobs& jobs);

    /// List and migration of the stations.
    compose::StationsHealth stations;
    /// Load, write and resume of the state.
    compose::PlaybackHealth playback;
    /// Selected source, standby and route.
    compose::SourceHealth source;
    /// The parts as one section, or why they were refused.
    std::expected<boot::GroupHealthSection, boot::GroupHealthError> group;
};

/// The services of the radio.
// uses-cert: stamp GOLD D7BD-B2A6-4B97-05D8
struct ServicesSide {
    /// Builds everything in order; reads, writes and commands nothing.
    explicit ServicesSide(const ServicesSideParts& parts);

    /// The archives.
    LibrarySide library;
    /// Selector and resume.
    ListeningSide listening;
    /// The periodic works.
    ServiceJobs jobs;
    /// The health parts.
    ServicesSections sections;
};

/// Loads stations, then playback state, before the loop starts. A failed
/// load leaves the defaults and the start goes on. It writes only when the
/// legacy station list is imported.
[[nodiscard]] compose::BootReport loadServices(ServicesSide& side);

}  // namespace firmware
