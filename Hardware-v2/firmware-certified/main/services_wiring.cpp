// uses-cert: stamp-file GOLD E907-D610-3828-C752
/// @file
/// Composition of the services: the glue adapters and the groups, built in
/// the order of the approved recipe (composizione-servizi.md, section 10).
#include "services_wiring.hpp"

#include <array>
#include <cmath>
#include <variant>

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

/// Why the radio did not tune, as the services say it.
// uses-cert: stamp GOLD 0A3F-67E7-D022-2494
svc::TuneError tuneErrorOf(api::PortFailure failure) noexcept
{
    switch (failure) {
    case api::PortFailure::AnalogOff:
        return svc::TuneError::AnalogOff;
    case api::PortFailure::Timeout:
        return svc::TuneError::Timeout;
    case api::PortFailure::Unavailable:
    case api::PortFailure::NotBooted:
    case api::PortFailure::Busy:
        return svc::TuneError::NotReady;
    default:
        return svc::TuneError::Rejected;
    }
}

}  // namespace

// uses-cert: stamp GOLD 840F-027F-ED30-0ACA
void SourceWait::wait(core::Delay<core::ms> time)
{
    delay_.wait(time);
}

// uses-cert: stamp GOLD 54C3-2223-C403-E081
std::expected<void, svc::TuneError> TunerTarget::tune(
    const svc::TuneTarget& target)
{
    if (const auto* dab = std::get_if<svc::DabTarget>(&target)) {
        return tuneDab(*dab);
    }
    const auto* frequency =
        std::get_if<core::Frequency<core::kHz>>(&target);
    if (frequency == nullptr) {
        return std::unexpected(svc::TuneError::Rejected);
    }
    api::TuneRequest asked{.band = api::TunerBand::Fm};
    asked.frequencyKhz = frequency->value();
    return request(asked);
}

// uses-cert: stamp GOLD 9F08-227A-E8A7-524B
std::expected<void, svc::TuneError> TunerTarget::request(
    const api::TuneRequest& asked)
{
    const auto tuned = tuner_.tune(asked);
    if (!tuned) {
        return std::unexpected(tuneErrorOf(tuned.error()));
    }
    return {};
}

// uses-cert: stamp GOLD C4F2-E4F9-C03A-78F7
std::expected<void, svc::TuneError> TunerTarget::tuneDab(
    const svc::DabTarget& target)
{
    const auto reached = reachEnsemble(target.channel);
    if (!reached || !target.serviceId || !target.componentId) {
        return reached;
    }
    const auto played =
        tuner_.play({*target.serviceId, *target.componentId});
    if (!played) {
        return std::unexpected(playErrorOf(played.error()));
    }
    return {};
}

// uses-cert: stamp GOLD 2D8E-5E11-8BB7-AF78
std::expected<void, svc::TuneError> TunerTarget::reachEnsemble(
    radio::DabChannel channel)
{
    if (isOnEnsemble(channel)) {
        return {};
    }
    api::TuneRequest asked{.band = api::TunerBand::Dab};
    asked.freqIndex = channel.index().value();
    return request(asked);
}

// uses-cert: stamp GOLD 50BC-C594-AD10-1509
bool TunerTarget::isOnEnsemble(radio::DabChannel channel) const
{
    const auto now = tuner_.status();
    return now && now->booted && now->band == api::TunerBand::Dab &&
           now->dab &&
           now->dab->signal.freqIndex == channel.index().value();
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

/// Whether the source is one of the two radio bands.
// uses-cert: stamp GOLD D82E-9D8B-6294-61C8
bool isRadioBand(svc::AudioSource source) noexcept
{
    return source == svc::AudioSource::Fm || source == svc::AudioSource::Dab;
}

}  // namespace

// uses-cert: stamp GOLD 99C6-E5D4-1F1D-BBE7
ListenerDesk::ListenerDesk(svc::ISourceSelect& selection,
                           svc::IListenerChoice& choice,
                           const core::IMonotonicClock& clock) noexcept
    : selection_(selection), choice_(choice), clock_(clock)
{
}

// uses-cert: stamp GOLD E3B7-FFA8-1E14-ACF2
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

// uses-cert: stamp GOLD 0344-5E96-B275-BA44
void ListenerDesk::volumeChosen(double db)
{
    using Tenth = core::ddB::Scale;
    using Rep = core::Level<core::ddB>::Rep;
    const auto tenths = std::lround(db * Tenth::den / Tenth::num);
    const auto level = core::VolumeLevel::make(
        core::Level<core::ddB>{static_cast<Rep>(tenths)});
    if (level) {
        static_cast<void>(choice_.chooseVolume(*level, clock_.now()));
    }
}

// uses-cert: stamp GOLD 8F8F-BABB-A379-B7A8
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

// uses-cert: stamp GOLD 5A25-AF00-3C97-A8AE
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
