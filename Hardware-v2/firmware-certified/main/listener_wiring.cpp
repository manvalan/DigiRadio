// uses-cert: stamp-file GOLD 81EF-BC9A-56C6-91E2
/// @file
/// Composition of the ports of the routes: what the listener asks is brought
/// to the radio and the DSP and recorded.
#include "services_wiring.hpp"

#include <cmath>

namespace firmware {

namespace {

/// The source of the services a route asks for; the radio is the band last
/// listened to.
// uses-cert: stamp GOLD 9ECE-0C74-0F1B-E559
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
// uses-cert: stamp GOLD A539-18E6-57FE-F373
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
// uses-cert: stamp GOLD 8F54-289D-4884-44D1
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

/// Whether a profile asks for another volume than the one shown, to the
/// tenth of a decibel. The same one sent back, as with a change of the
/// equalizer, is no volume command: it must not save a step of the ramp.
// uses-cert: stamp GOLD B528-55AF-2564-C89B
bool volumeMoved(const api::MasterView& asked,
                 const api::MasterView& shown) noexcept
{
    return savedVolumeOf(asked.leftDb) != savedVolumeOf(shown.leftDb);
}

/// Whether the source is one of the two radio bands.
// uses-cert: stamp GOLD CB77-974A-6945-AC38
bool isRadioBand(svc::AudioSource source) noexcept
{
    return source == svc::AudioSource::Fm || source == svc::AudioSource::Dab;
}

}  // namespace

// uses-cert: stamp GOLD 8EAC-C562-7B10-3987
ListenerDesk::ListenerDesk(svc::ISourceSelect& selection,
                           svc::IListenerChoice& choice,
                           svc::IResumeRamp& ramp,
                           const core::IMonotonicClock& clock) noexcept
    : selection_(selection), choice_(choice), ramp_(ramp), clock_(clock)
{
}

// uses-cert: stamp GOLD 6C4C-9FF1-AC78-864F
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

// uses-cert: stamp GOLD FCAC-9548-E2CE-3672
void ListenerDesk::takeVolume()
{
    ramp_.cancel();
}

// uses-cert: stamp GOLD CED3-CAA3-C31C-7A4F
void ListenerDesk::volumeChosen(double db)
{
    static_cast<void>(choice_.chooseVolume(savedVolumeOf(db), clock_.now()));
}

// uses-cert: stamp GOLD 4F66-30FC-F92B-B35A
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

// uses-cert: stamp GOLD 6A5F-0629-886C-6FFF
void ListenerDesk::recordSource(svc::AudioSource source)
{
    static_cast<void>(choice_.chooseSource(source, clock_.now()));
}

// uses-cert: stamp GOLD 51FF-D5D4-04AA-ABE0
RecordingTuner::RecordingTuner(api::ITunerControl& tuner,
                               ListenerDesk& desk) noexcept
    : tuner_(tuner), desk_(desk)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD AA69-2977-1E2E-0088
RecordingTuner::status() const
{
    return tuner_.status();
}

// uses-cert: stamp GOLD 6E2A-6011-000B-7563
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

// uses-cert: stamp GOLD 11DA-7647-3057-F196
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
// uses-cert: stamp GOLD 7DB4-0C3B-CFCA-90A3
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
// uses-cert: stamp GOLD 3592-1D7B-7891-8FF4
RecordingTuner::services() const
{
    return tuner_.services();
}

// uses-cert: stamp GOLD 8D2A-D24F-C641-B934
void RecordingTuner::recordFm(core::Frequency<core::kHz> frequency)
{
    desk_.stationChosen(frequency, svc::AudioSource::Fm);
}

/// The ensemble is the one the radio says it is on.
// uses-cert: stamp GOLD 9F34-6AB2-558A-5054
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

// uses-cert: stamp GOLD 4A13-72C7-D187-9805
RecordingAudio::RecordingAudio(api::IAudioControl& audio,
                               ListenerDesk& desk) noexcept
    : audio_(audio), desk_(desk)
{
}

std::expected<api::AudioProfileView, api::PortFailure>
// uses-cert: stamp GOLD 5B18-338A-5378-A0D0
RecordingAudio::profile() const
{
    return audio_.profile();
}

// uses-cert: stamp GOLD 70A8-F25B-9606-7D6F
std::expected<void, api::PortFailure> RecordingAudio::apply(
    const api::AudioProfileView& profile)
{
    const auto now = audio_.profile();
    if (!now) {
        return std::unexpected(now.error());
    }
    api::AudioProfileView unrouted = profile;
    unrouted.source = now->source;
    const bool moved = volumeMoved(profile.master, now->master);
    if (moved) {
        desk_.takeVolume();
    }
    const auto applied = audio_.apply(unrouted);
    if (!applied) {
        return applied;
    }
    if (moved) {
        desk_.volumeChosen(profile.master.leftDb);
    }
    return desk_.askSource(profile.source).transform_error(portFailureOf);
}

// uses-cert: stamp GOLD 1F4E-AE3A-42BB-420C
ListenerPorts::ListenerPorts(const ListenerPortParts& parts) noexcept
    : desk(parts.services.listening.selector,
           parts.services.library.playback, parts.services.listening.ramp,
           parts.clock),
      tuner(parts.tuner, desk),
      audio(parts.audio, desk)
{
}

}  // namespace firmware
