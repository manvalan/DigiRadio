// uses-cert: stamp-file GOLD 92BB-7F65-6C5B-007A
/// @file
/// Composition of the services: the glue adapters and the groups, built in
/// the order of the approved recipe (composizione-servizi.md, section 10).
#include "services_wiring.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <variant>

#include "services_constants.hpp"

namespace firmware {

namespace {

/// Why the service of a tuned ensemble did not play: with the radio on the
/// channel, anything but a busy radio or a supply that went off means the
/// station is not there.
// uses-cert: stamp GOLD 7D60-6972-ADA5-45D5
svc::TuneError playErrorOf(api::PortFailure failure) noexcept
{
    switch (failure) {
    case api::PortFailure::AnalogOff:
        return svc::TuneError::AnalogOff;
    case api::PortFailure::Busy:
        return svc::TuneError::NotReady;
    default:
        return svc::TuneError::Rejected;
    }
}

/// Why the radio did not tune, as the services say it. A radio that is
/// there and cannot is refusing, so that the restore gives up in the end.
// uses-cert: stamp GOLD 355A-C471-8060-F8FC
svc::TuneError tuneErrorOf(api::PortFailure failure) noexcept
{
    switch (failure) {
    case api::PortFailure::AnalogOff:
        return svc::TuneError::AnalogOff;
    case api::PortFailure::Timeout:
        return svc::TuneError::Timeout;
    case api::PortFailure::NotBooted:
    case api::PortFailure::Busy:
        return svc::TuneError::NotReady;
    default:
        return svc::TuneError::Rejected;
    }
}

/// The band and channel of a target; Rejected for one with neither.
// uses-cert: stamp GOLD 2680-07FF-1607-6DDA
std::expected<api::TuneRequest, svc::TuneError> requestOf(
    const svc::TuneTarget& target)
{
    api::TuneRequest asked{.band = api::TunerBand::Dab};
    if (const auto* dab = std::get_if<svc::DabTarget>(&target)) {
        asked.freqIndex = dab->channel.index().value();
        return asked;
    }
    const auto* frequency =
        std::get_if<core::Frequency<core::kHz>>(&target);
    if (frequency == nullptr) {
        return std::unexpected(svc::TuneError::Rejected);
    }
    asked.band = api::TunerBand::Fm;
    asked.frequencyKhz = frequency->value();
    return asked;
}

/// Whether two requests ask for the same place.
// uses-cert: stamp GOLD 715D-4EEA-327B-9BD1
bool samePlace(const api::TuneRequest& one,
               const api::TuneRequest& other) noexcept
{
    return one.band == other.band && one.freqIndex == other.freqIndex &&
           one.frequencyKhz == other.frequencyKhz;
}

/// Whether the radio says it is on the place asked.
// uses-cert: stamp GOLD 105A-7173-9683-2C0F
bool isOn(const api::TunerStatusView& now,
          const api::TuneRequest& asked) noexcept
{
    if (!now.booted || now.band != asked.band) {
        return false;
    }
    if (asked.band == api::TunerBand::Dab) {
        return now.dab && now.dab->signal.freqIndex == asked.freqIndex;
    }
    return now.fm && now.fm->signal.frequencyKhz == asked.frequencyKhz;
}

/// The programme a target names, if it names one.
// uses-cert: stamp GOLD FE3C-5D7D-67D4-2135
std::optional<api::PlayRequest> programmeOf(
    const svc::TuneTarget& target) noexcept
{
    const auto* dab = std::get_if<svc::DabTarget>(&target);
    if (dab == nullptr || !dab->serviceId || !dab->componentId) {
        return std::nullopt;
    }
    return api::PlayRequest{*dab->serviceId, *dab->componentId};
}

}  // namespace

// uses-cert: stamp GOLD 840F-027F-ED30-0ACA
void SourceWait::wait(core::Delay<core::ms> time)
{
    delay_.wait(time);
}

// uses-cert: stamp GOLD 0D84-8929-CDE0-14D7
std::expected<void, svc::TuneError> TunerTarget::tune(
    const svc::TuneTarget& target)
{
    const auto asked = requestOf(target);
    if (!asked) {
        return std::unexpected(asked.error());
    }
    const auto now = tuner_.status();
    if (!now) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    if (!isOn(*now, *asked)) {
        return reach(target, *asked);
    }
    pending_.reset();
    return playProgramme(target);
}

/// The programme of a DAB target is played by a later call.
// uses-cert: stamp GOLD A746-A0FA-8F1F-A2CE
std::expected<void, svc::TuneError> TunerTarget::reach(
    const svc::TuneTarget& target, const api::TuneRequest& asked)
{
    const auto approached = approach(asked);
    if (!approached) {
        return approached;
    }
    if (programmeOf(target)) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    pending_.reset();
    return {};
}

// uses-cert: stamp GOLD BE19-DD5D-2AD6-00E9
std::expected<void, svc::TuneError> TunerTarget::approach(
    const api::TuneRequest& asked)
{
    if (!pending_ || !samePlace(pending_->asked, asked)) {
        pending_ = Pending{asked, std::nullopt};
        return std::unexpected(svc::TuneError::NotReady);
    }
    if (!pending_->waitLeft) {
        return submit(asked);
    }
    if (--*pending_->waitLeft > 0) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    pending_.reset();
    return std::unexpected(svc::TuneError::Timeout);
}

/// A tune that answered, or is still running, is waited for; a refused one
/// is asked again by a later call.
// uses-cert: stamp GOLD 3771-A4E7-233C-8A7B
std::expected<void, svc::TuneError> TunerTarget::submit(
    const api::TuneRequest& asked)
{
    pending_->waitLeft = kResumeTuneWaitCalls;
    const auto tuned = tuner_.tune(asked);
    if (tuned) {
        return {};
    }
    if (tuned.error() == api::PortFailure::Timeout) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    pending_.reset();
    return std::unexpected(tuneErrorOf(tuned.error()));
}

// uses-cert: stamp GOLD 68DF-71F5-9254-B0D3
std::expected<void, svc::TuneError> TunerTarget::playProgramme(
    const svc::TuneTarget& target)
{
    const auto programme = programmeOf(target);
    if (!programme) {
        return {};
    }
    const auto played = tuner_.play(*programme);
    if (!played) {
        return std::unexpected(playErrorOf(played.error()));
    }
    return {};
}

// uses-cert: stamp GOLD 9E53-0813-8EB0-FD17
std::expected<void, svc::SourceError> NoSourceProfile::apply(
    svc::AudioSource)
{
    return {};
}

// uses-cert: stamp GOLD D963-090D-BBF2-C143
void ServicesHealthBridge::bind(const boot::IHealthSection& section) noexcept
{
    section_.store(&section);
}

// uses-cert: stamp GOLD 8DDE-DA1B-73FC-7064
boot::SectionName ServicesHealthBridge::name() const
{
    return boot::SectionName::fixed("services");
}

// uses-cert: stamp GOLD A14E-C995-0203-EBBF
std::optional<boot::SectionValue> ServicesHealthBridge::renderValue() const
{
    const boot::IHealthSection* section = section_.load();
    if (section == nullptr) {
        return std::nullopt;
    }
    return section->renderValue();
}

// uses-cert: stamp GOLD 418E-9C60-62F6-56EA
LibrarySide::LibrarySide(boot_shell::IEspNvsApi& nvs)
    : values(nvs),
      legacy(nvs),
      stations(values),
      migration(values, legacy, stations),
      watch(migration),
      reloader(watch),
      playback(values)
{
}

// uses-cert: stamp GOLD F9E6-6B7F-E436-AEC2
ListeningAdapters::ListeningAdapters(const ServicesSideParts& parts,
                                     const svc::IPlaybackView& view) noexcept
    : wait(parts.delay),
      tuner(parts.tuner),
      chosen(view),
      cycle(parts.analog)
{
}

/// The selector starts on FM; the resume then asks for the saved source.
// uses-cert: stamp GOLD 73AD-7526-8158-D085
ListeningSide::ListeningSide(const ServicesSideParts& parts,
                             svc_shell::LockedPlaybackMemory& playback)
    : adapters(parts, playback),
      selector(svc::SourcePorts{parts.route, parts.mute, parts.analog,
                                adapters.wait, parts.volume, adapters.chosen,
                                adapters.profile},
               svc::AudioSource::Fm),
      resumed(selector, playback),
      resume(svc::ResumePorts{playback, parts.volume, resumed,
                              adapters.tuner, adapters.cycle}),
      standby(selector, adapters.cycle)
{
}

namespace {

/// The works in the order of the loop. A list of this size is never refused.
// uses-cert: stamp GOLD EE21-E86F-854E-AD53
boot::PeriodicList listOf(core::IPeriodic& reloader, ServiceJobs& jobs)
{
    const auto works = std::to_array<core::IPeriodic*>(
        {&reloader, &jobs.write, &jobs.resumeJob, &jobs.sync});
    static_assert(std::tuple_size_v<decltype(works)> <=
                  boot::kMaxPeriodicJobs);
    return *boot::PeriodicList::make(works);
}

}  // namespace

// uses-cert: stamp GOLD 7946-E7B4-1D22-5CA4
ServiceJobs::ServiceJobs(LibrarySide& library, ListeningSide& listening)
    : write(library.playback),
      resumeJob(listening.resume),
      sync(listening.selector, resumeJob),
      list(listOf(library.reloader, *this))
{
}

// uses-cert: stamp GOLD 9C89-F7C2-3447-9C35
ServicesSections::ServicesSections(const LibrarySide& library,
                                   const ListeningSide& listening,
                                   const ServiceJobs& jobs)
    : stations(library.stations, library.migration, library.watch),
      playback(library.playback, jobs.resumeJob),
      source(listening.selector, listening.standby, jobs.sync),
      group(boot::GroupHealthSection::make(
          boot::SectionName::fixed("services"),
          std::to_array<const boot::IHealthSection*>(
              {&stations, &playback, &source})))
{
}

// uses-cert: stamp GOLD 12A4-7210-A173-AF9C
ServicesSide::ServicesSide(const ServicesSideParts& parts)
    : library(parts.nvs),
      listening(parts, library.playback),
      jobs(library, listening),
      sections(library, listening, jobs)
{
}

namespace {

/// The source of the services a route asks for; the radio is the band last
/// listened to.
// uses-cert: stamp GOLD 8B85-DAEA-1AC5-806B
svc::AudioSource sourceOf(api::AudioSource asked,
                          svc::AudioSource lastRadio) noexcept
{
    switch (asked) {
    case api::AudioSource::Bluetooth:
        return svc::AudioSource::Bluetooth;
    case api::AudioSource::Beep:
        return svc::AudioSource::Beep;
    case api::AudioSource::Esp32:
        return svc::AudioSource::Esp32;
    case api::AudioSource::Radio:
        break;
    }
    return lastRadio;
}

/// Why the source of a profile was not taken, as the route says it.
// uses-cert: stamp GOLD 9A22-D1C7-A30C-3F53
api::PortFailure portFailureOf(svc::SourceError error) noexcept
{
    switch (error) {
    case svc::SourceError::AnalogOff:
        return api::PortFailure::AnalogOff;
    case svc::SourceError::Unavailable:
        return api::PortFailure::Rejected;
    default:
        return api::PortFailure::Unavailable;
    }
}

/// The volume to remember for one the DSP took, in dB. The app goes below
/// the range that can be saved: the nearest volume of the range is kept.
// uses-cert: stamp GOLD E313-2AD3-8734-7236
core::VolumeLevel savedVolumeOf(double db) noexcept
{
    using Tenth = core::ddB::Scale;
    using Range = core::VolumeRange;
    const double tenths = db * Tenth::den / Tenth::num;
    const double held = std::clamp<double>(
        tenths, Range::kMin.value(), Range::kMax.value());
    return *core::VolumeLevel::make(core::Level<core::ddB>{
        static_cast<core::Level<core::ddB>::Rep>(std::lround(held))});
}

/// Whether the source is one of the two radio bands.
// uses-cert: stamp GOLD D82E-9D8B-6294-61C8
bool isRadioBand(svc::AudioSource source) noexcept
{
    return source == svc::AudioSource::Fm || source == svc::AudioSource::Dab;
}

}  // namespace

// uses-cert: stamp GOLD 33F6-0A73-AB52-A79C
ListenerDesk::ListenerDesk(svc::ISourceSelect& selection,
                           svc::IListenerChoice& choice,
                           const core::IMonotonicClock& clock) noexcept
    : selection_(selection), choice_(choice), clock_(clock)
{
}

// uses-cert: stamp GOLD A262-674E-3DEF-A6B4
void ListenerDesk::stationChosen(const svc::TuneTarget& station,
                                 svc::AudioSource band)
{
    // A target the saved state cannot hold is left as it was.
    static_cast<void>(choice_.chooseStation(station, clock_.now()));
    // A selection that fails is brought back by the sync of the loop.
    if (isRadioBand(selection_.current()) && selection_.select(band)) {
        recordSource(band);
    }
}

// uses-cert: stamp GOLD 91EA-176F-4660-D8DE
void ListenerDesk::volumeChosen(double db)
{
    static_cast<void>(choice_.chooseVolume(savedVolumeOf(db), clock_.now()));
}

// uses-cert: stamp GOLD 3326-3C34-02E9-535F
std::expected<void, svc::SourceError> ListenerDesk::askSource(
    api::AudioSource asked)
{
    const svc::AudioSource wanted = sourceOf(asked, selection_.lastRadio());
    const auto selected = selection_.select(wanted);
    if (selected && wanted != svc::AudioSource::Beep) {
        recordSource(wanted);
    }
    return selected;
}

// uses-cert: stamp GOLD 03DA-D255-2825-710C
void ListenerDesk::recordSource(svc::AudioSource source)
{
    static_cast<void>(choice_.chooseSource(source, clock_.now()));
}

// uses-cert: stamp GOLD 7E6A-8CBD-3251-1B94
RecordingTuner::RecordingTuner(api::ITunerControl& tuner,
                               ListenerDesk& desk) noexcept
    : tuner_(tuner), desk_(desk)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 2C2E-61B0-9981-D0F5
RecordingTuner::status() const
{
    return tuner_.status();
}

// uses-cert: stamp GOLD EFF0-6061-470A-5C66
std::expected<api::TunerStatusView, api::PortFailure> RecordingTuner::tune(
    const api::TuneRequest& request)
{
    auto tuned = tuner_.tune(request);
    if (tuned && request.band == api::TunerBand::Fm) {
        recordFm(core::Frequency<core::kHz>{
            static_cast<std::int32_t>(request.frequencyKhz)});
    }
    return tuned;
}

// uses-cert: stamp GOLD 7820-86E5-CDA1-2C54
std::expected<void, api::PortFailure> RecordingTuner::play(
    const api::PlayRequest& request)
{
    const auto played = tuner_.play(request);
    if (played) {
        recordProgramme(request);
    }
    return played;
}

std::expected<core::Frequency<core::kHz>, api::PortFailure>
// uses-cert: stamp GOLD A877-6FFF-D7FC-18B9
RecordingTuner::seek(api::SeekDirection direction,
                     core::Delay<core::ms> within)
{
    const auto reached = tuner_.seek(direction, within);
    if (reached) {
        recordFm(*reached);
    }
    return reached;
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 0ED1-3D17-94D9-38FF
RecordingTuner::services() const
{
    return tuner_.services();
}

// uses-cert: stamp GOLD 958A-F531-AA00-9320
void RecordingTuner::recordFm(core::Frequency<core::kHz> frequency)
{
    desk_.stationChosen(frequency, svc::AudioSource::Fm);
}

/// The ensemble is the one the radio says it is on.
// uses-cert: stamp GOLD AF83-EAB0-6BF9-4B3E
void RecordingTuner::recordProgramme(const api::PlayRequest& request)
{
    const auto now = tuner_.status();
    if (!now || !now->dab) {
        return;
    }
    const auto channel =
        radio::DabChannel::fromIndex(now->dab->signal.freqIndex);
    if (channel) {
        desk_.stationChosen(
            svc::DabTarget{*channel, request.serviceId, request.componentId},
            svc::AudioSource::Dab);
    }
}

// uses-cert: stamp GOLD 0B04-FFF4-3796-2C5C
RecordingAudio::RecordingAudio(api::IAudioControl& audio,
                               ListenerDesk& desk) noexcept
    : audio_(audio), desk_(desk)
{
}

std::expected<api::AudioProfileView, api::PortFailure>
// uses-cert: stamp GOLD 1972-7B66-A6A4-1784
RecordingAudio::profile() const
{
    return audio_.profile();
}

// uses-cert: stamp GOLD 74B2-7D82-5701-8228
std::expected<void, api::PortFailure> RecordingAudio::apply(
    const api::AudioProfileView& profile)
{
    const auto now = audio_.profile();
    if (!now) {
        return std::unexpected(now.error());
    }
    api::AudioProfileView unrouted = profile;
    unrouted.source = now->source;
    const auto applied = audio_.apply(unrouted);
    if (!applied) {
        return applied;
    }
    desk_.volumeChosen(profile.master.leftDb);
    return desk_.askSource(profile.source).transform_error(portFailureOf);
}

// uses-cert: stamp GOLD F671-62E7-DBD2-3376
ListenerPorts::ListenerPorts(const ListenerPortParts& parts) noexcept
    : desk(parts.services.listening.selector,
           parts.services.library.playback, parts.clock),
      tuner(parts.tuner, desk),
      audio(parts.audio, desk)
{
}

// uses-cert: stamp GOLD 68B8-486C-189C-ECBF
compose::BootReport loadServices(ServicesSide& side)
{
    return compose::ServicesBoot{
        {side.library.watch, side.library.playback}}
        .run();
}

}  // namespace firmware
