// uses-cert: stamp-file GOLD E2AE-A4B2-1D7E-E279
/// @file
/// Composition of the services (chapter 10): their stores, the source
/// selector with its wait after the mute, the resume of the saved playback
/// state and the works of the services loop. Plain C++: it asks the board
/// only for ports, and building it touches no hardware and writes nothing.
#pragma once

#include <atomic>
#include <expected>
#include <optional>

#include "api/audio_control.hpp"
#include "api/mixer.hpp"
#include "api/tuner_control.hpp"
#include "boot/delay.hpp"
#include "boot/group_health_section.hpp"
#include "boot/periodic_compose.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "core/monotonic_clock.hpp"
#include "composition/late_tuner_control.hpp"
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
#include "svc/resume_ramp.hpp"
#include "svc/source_selector.hpp"
#include "svc/station_migration.hpp"
#include "svc/tune_target_port.hpp"
#include "svc_shell/locked_playback_memory.hpp"
#include "svc_shell/locked_station_store.hpp"
#include "svc_shell/nvs_legacy_stations.hpp"
#include "svc_shell/nvs_services_store.hpp"
#include "svc_shell/station_reloader.hpp"

namespace firmware {

/// The tuner of each of the two who use it.
// uses-cert: stamp GOLD 69DE-10F9-CBF1-A14D
struct RadioAccess {
    /// For the routes: a call waits for its outcome.
    composition::LateTunerControl routes;
    /// For the restore on the services task: short waits.
    composition::LateTunerControl restore;
};

/// What the services are built over.
// uses-cert: stamp GOLD D652-3720-334D-F401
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
// uses-cert: stamp GOLD AE0A-2859-66D9-AFC3
class SourceWait final : public svc::IWait {
public:
    /// The delay must outlive the wait.
    // uses-cert: stamp GOLD 341E-4341-65AF-C21D
    explicit SourceWait(boot::IDelay& delay) noexcept : delay_(delay) {}

    /// Blocks the calling task for the given time.
    void wait(core::Delay<core::ms> time) override;

private:
    boot::IDelay& delay_;
};

/// The saved station tuned through the tuner port of the radio, over as
/// many calls as the radio needs: each call waits for it once at most. The
/// first notes the target, the next asks the tune; a DAB programme is played
/// by a later one, on an ensemble the radio says it is on. A tune still
/// running is not asked again, which would drop the list of services; past
/// kResumeTuneWaitCalls it is a failed attempt. NotReady until then, and
/// while there is no radio.
// uses-cert: stamp GOLD 71BE-E33E-9EC0-6447
class TunerTarget final : public svc::ITuneTarget {
public:
    /// The tuner must outlive the target.
    // uses-cert: stamp GOLD 92BC-79E6-B518-C8BE
    explicit TunerTarget(api::ITunerControl& tuner) noexcept : tuner_(tuner)
    {
    }

    /// One step; success once the target plays. Blocks as long as one call
    /// of the port.
    [[nodiscard]] std::expected<void, svc::TuneError> tune(
        const svc::TuneTarget& target) override;

private:
    /// A tune noted or running.
    // uses-cert: stamp GOLD E7A2-804B-DEF6-700E
    struct Pending {
        /// What was asked.
        api::TuneRequest asked;
        /// Calls still waited for it; none until it is asked.
        std::optional<int> waitLeft;
    };

    /// Brings the radio to the place of the target.
    [[nodiscard]] std::expected<void, svc::TuneError> reach(
        const svc::TuneTarget& target, const api::TuneRequest& asked);
    /// Notes, asks or waits for the tune.
    [[nodiscard]] std::expected<void, svc::TuneError> approach(
        const api::TuneRequest& asked);
    [[nodiscard]] std::expected<void, svc::TuneError> submit(
        const api::TuneRequest& asked);
    [[nodiscard]] std::expected<void, svc::TuneError> playProgramme(
        const svc::TuneTarget& target);

    api::ITunerControl& tuner_;
    std::optional<Pending> pending_;
};

/// The source profile until the sound profiles are composed: a change of
/// source writes no profile.
// uses-cert: stamp GOLD BDDD-192B-0669-0E21
class NoSourceProfile final : public svc::ISourceProfile {
public:
    /// Succeeds without writing anything.
    [[nodiscard]] std::expected<void, svc::SourceError> apply(
        svc::AudioSource source) override;
};

/// The "services" member of the health card for a card built before the
/// services: null until bound. Bound once, read from any task.
// uses-cert: stamp GOLD F725-E63A-6BAA-5A7D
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
// uses-cert: stamp GOLD 4049-6D96-B881-33CF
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
// uses-cert: stamp GOLD A9E3-25B6-DBF8-5698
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
// uses-cert: stamp GOLD 036B-35EB-8CCF-EC89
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
    /// Back to the saved volume after a power-on, a step each round.
    svc::ResumeRamp ramp;
    /// Volume, source and station again after each analog power-on.
    svc::PlaybackResume resume;
    /// The standby that timer and alarms will share.
    compose::StandbyLedger standby;
};

/// The works of the services loop, in their order: reloader, write, resume,
/// ramp, sync. The ramp comes after the resume, which ends it when the
/// supply goes off.
// uses-cert: stamp GOLD 4CC6-4178-A36E-70E7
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
// uses-cert: stamp GOLD B397-2905-39B8-06CB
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
// uses-cert: stamp GOLD 82F2-9CA7-76A8-EAB0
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

/// Acts on what the listener asked through a route: brings the source there
/// through the selector and records the choice, which the loop writes to
/// NVS once it has been quiet.
// uses-cert: stamp GOLD F79F-4771-67ED-6B53
class ListenerDesk final {
public:
    /// All four must outlive the desk.
    ListenerDesk(svc::ISourceSelect& selection, svc::IListenerChoice& choice,
                 svc::IResumeRamp& ramp,
                 const core::IMonotonicClock& clock) noexcept;

    /// Records a station that plays and, with the radio selected, its band.
    void stationChosen(const svc::TuneTarget& station, svc::AudioSource band);

    /// Ends the climb after a power-on: the listener sets the volume. To
    /// call before the volume is commanded.
    void takeVolume();

    /// Records a volume the DSP took, in dB, held within the saved range.
    void volumeChosen(double db);

    /// Selects the source and records it; a beep is not recorded.
    [[nodiscard]] std::expected<void, svc::SourceError> askSource(
        api::AudioSource asked);

private:
    void recordSource(svc::AudioSource source);

    svc::ISourceSelect& selection_;
    svc::IListenerChoice& choice_;
    svc::IResumeRamp& ramp_;
    const core::IMonotonicClock& clock_;
};

/// The tuner port of the routes: what plays because of it is recorded. A DAB
/// tune alone plays nothing; its programme is recorded when it plays.
// uses-cert: stamp GOLD 54B1-21F7-23AA-06F2
class RecordingTuner final : public api::ITunerControl {
public:
    /// Both must outlive the port.
    RecordingTuner(api::ITunerControl& tuner, ListenerDesk& desk) noexcept;

    /// The tuner's state.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    status() const override;

    /// Tunes; records an FM frequency.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& request) override;

    /// Plays; records the ensemble and the programme.
    [[nodiscard]] std::expected<void, api::PortFailure> play(
        const api::PlayRequest& request) override;

    /// Seeks; records the frequency reached.
    [[nodiscard]] std::expected<core::Frequency<core::kHz>, api::PortFailure>
    seek(api::SeekDirection direction,
         core::Delay<core::ms> within) override;

    /// The tuner's programmes.
    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    services() const override;

private:
    void recordFm(core::Frequency<core::kHz> frequency);
    void recordProgramme(const api::PlayRequest& request);

    api::ITunerControl& tuner_;
    ListenerDesk& desk_;
};

/// The audio port of the routes: the DSP port takes sound and volume with
/// its source unchanged, the selector changes the source, and both are
/// recorded. A profile with another master volume than the one shown is a
/// volume command: it ends the resume ramp and is recorded.
// uses-cert: stamp GOLD 3E4A-5D4E-5F02-C204
class RecordingAudio final : public api::IAudioControl {
public:
    /// Both must outlive the port.
    RecordingAudio(api::IAudioControl& audio, ListenerDesk& desk) noexcept;

    /// The DSP's profile.
    [[nodiscard]] std::expected<api::AudioProfileView, api::PortFailure>
    profile() const override;

    /// Applies the profile; a refused one changes and records nothing.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::AudioProfileView& profile) override;

private:
    api::IAudioControl& audio_;
    ListenerDesk& desk_;
};

/// The mixer port of the routes: the DSP port carries the changes out, and
/// a moved speaker level is a volume command, ended and recorded as the one
/// of the audio profile.
// uses-cert: stamp GOLD 3E6D-85EA-8365-3AA9
class RecordingMixer final : public api::IMixer {
public:
    /// Both must outlive the port.
    RecordingMixer(api::IMixer& mixer, ListenerDesk& desk) noexcept;

    /// The DSP's mixer.
    [[nodiscard]] api::MixerView view() const override;

    /// Applies the changes. A moved speaker level is recorded when the
    /// speaker has it, also in a request refused further on; else nothing.
    [[nodiscard]] std::expected<void, api::MixerFailure> apply(
        std::span<const dsp::MixerChange> changes) override;

private:
    [[nodiscard]] bool speakerAt(core::Level<core::ddB> level) const;

    api::IMixer& mixer_;
    ListenerDesk& desk_;
};

/// What the ports of the routes are built over.
// uses-cert: stamp GOLD 4687-6B89-C554-2EBE
struct ListenerPortParts {
    /// The radio.
    api::ITunerControl& tuner;
    /// The audio processing.
    api::IAudioControl& audio;
    /// Selector and saved state.
    ServicesSide& services;
    /// The clock the choices are dated with.
    const core::IMonotonicClock& clock;
    /// The mixer of the audio processing.
    api::IMixer& mixer;
};

/// The ports the routes are given in place of the radio and the DSP ones.
// uses-cert: stamp GOLD 6408-86DA-3423-3936
struct ListenerPorts {
    /// Builds them; commands nothing.
    explicit ListenerPorts(const ListenerPortParts& parts) noexcept;

    /// Selector and records.
    ListenerDesk desk;
    /// For the tuner routes.
    RecordingTuner tuner;
    /// For the audio profile route.
    RecordingAudio audio;
    /// For the mixer route.
    RecordingMixer mixer;
};

/// Loads stations, then playback state, before the loop starts. A failed
/// load leaves the defaults and the start goes on. It writes only when the
/// legacy station list is imported.
[[nodiscard]] compose::BootReport loadServices(ServicesSide& side);

}  // namespace firmware
