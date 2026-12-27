// uses-cert: stamp-file GOLD EAD5-6CDA-0DE1-04ED
/// @file
/// Composition of the ports of the routes: what the listener asks is brought
/// to the radio and the DSP and recorded.
#include "services_wiring.hpp"

#include "api/held_source.hpp"

#include <cmath>

namespace firmware {

namespace {

/// The source of the services a route asks for; the radio is the band last
/// listened to.
// uses-cert: stamp GOLD 8423-A3DC-9443-B30D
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
// uses-cert: stamp GOLD 38B9-4BD0-9976-6529
api::PortFailure portFailureOf(svc::SourceError error) noexcept
{
    switch (error) {
    case svc::SourceError::AnalogOff:
        return api::PortFailure::AnalogOff;
    case svc::SourceError::Unavailable:
        return api::PortFailure::Rejected;
    default:
        return api::heldFailureOf(error).value_or(
            api::PortFailure::Unavailable);
    }
}

/// The volume to remember for one the DSP took, in dB. The app goes below
/// the range that can be saved: the nearest volume of the range is kept.
// uses-cert: stamp GOLD 3349-DFE4-F230-C6EA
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
// uses-cert: stamp GOLD 1946-B142-F6E4-9B39
bool volumeMoved(const api::MasterView& asked,
                 const api::MasterView& shown) noexcept
{
    return savedVolumeOf(asked.leftDb) != savedVolumeOf(shown.leftDb);
}

/// The level a request asks of the speaker, if it asks one.
// uses-cert: stamp GOLD ABEF-364C-85DD-C3C2
std::optional<core::Level<core::ddB>> speakerLevelOf(
    std::span<const dsp::MixerChange> changes) noexcept
{
    std::optional<core::Level<core::ddB>> wanted;
    for (const dsp::MixerChange& change : changes) {
        const auto* level = std::get_if<dsp::mixer::SetOutputLevel>(&change);
        if (level && level->output == dsp::MixerOutput::BtSpeaker) {
            wanted = level->level;
        }
    }
    return wanted;
}

/// A level in dB.
// uses-cert: stamp GOLD 07AA-C4B3-8C86-01A3
double decibelsOf(core::Level<core::ddB> level) noexcept
{
    using Tenth = core::ddB::Scale;
    return static_cast<double>(level.value()) * Tenth::num / Tenth::den;
}

/// Whether the source is one of the two radio bands.
// uses-cert: stamp GOLD 68FA-8289-11C6-0D04
bool isRadioBand(svc::AudioSource source) noexcept
{
    return source == svc::AudioSource::Fm || source == svc::AudioSource::Dab;
}

/// Asks the selector for a source other than the one in force. That one is
/// never asked again: a scene can leave the DSP on a source the selector
/// refuses, and every profile would be refused.
// uses-cert: stamp GOLD 8FA2-9D33-E0C5-96F1
std::expected<void, api::PortFailure> askAnother(ListenerDesk& desk,
    api::AudioSource asked, api::AudioSource inForce)
{
    if (asked == inForce) {
        return {};
    }
    return desk.askSource(asked).transform_error(portFailureOf);
}

}  // namespace

// uses-cert: stamp GOLD 4952-3BCE-CDFD-3284
ListenerDesk::ListenerDesk(svc::ISourceSelect& selection,
                           svc::IListenerChoice& choice,
                           svc::IResumeRamp& ramp,
                           const core::IMonotonicClock& clock) noexcept
    : selection_(selection), choice_(choice), ramp_(ramp), clock_(clock)
{
}

// uses-cert: stamp GOLD C1B6-94E3-CBA8-B5E8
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

// uses-cert: stamp GOLD 862D-B5F7-22F8-B7C9
void ListenerDesk::takeVolume()
{
    ramp_.cancel();
}

// uses-cert: stamp GOLD 9430-0C5A-6870-1320
void ListenerDesk::volumeChosen(double db)
{
    static_cast<void>(choice_.chooseVolume(savedVolumeOf(db), clock_.now()));
}

// uses-cert: stamp GOLD B75C-4906-5D54-7B49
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

// uses-cert: stamp GOLD A4B2-A425-19AC-A6EF
void ListenerDesk::recordSource(svc::AudioSource source)
{
    static_cast<void>(choice_.chooseSource(source, clock_.now()));
}

// uses-cert: stamp GOLD E2AB-19AD-7ADE-D6BD
RecordingTuner::RecordingTuner(api::ITunerControl& tuner,
                               ListenerDesk& desk) noexcept
    : tuner_(tuner), desk_(desk)
{
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD AB78-9849-16E2-AB1E
RecordingTuner::status() const
{
    return tuner_.status();
}

// uses-cert: stamp GOLD DFA4-5E3B-F9AE-193B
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

// uses-cert: stamp GOLD 96A2-FA55-BAA3-F934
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
// uses-cert: stamp GOLD 08A5-DFB1-147A-8DAA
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
// uses-cert: stamp GOLD 76DA-646F-8CB7-A60D
RecordingTuner::services() const
{
    return tuner_.services();
}

// uses-cert: stamp GOLD C203-64F3-DC07-64A9
void RecordingTuner::recordFm(core::Frequency<core::kHz> frequency)
{
    desk_.stationChosen(frequency, svc::AudioSource::Fm);
}

/// The ensemble is the one the radio says it is on.
// uses-cert: stamp GOLD 1457-CBEF-FA9F-8DFE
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

// uses-cert: stamp GOLD 0A62-1ED7-0414-4621
RecordingAudio::RecordingAudio(api::IAudioControl& audio,
                               ListenerDesk& desk) noexcept
    : audio_(audio), desk_(desk)
{
}

std::expected<api::AudioProfileView, api::PortFailure>
// uses-cert: stamp GOLD F79F-92F1-D979-0474
RecordingAudio::profile() const
{
    return audio_.profile();
}

// uses-cert: stamp GOLD 89BE-937C-3951-B5F4
std::expected<void, api::PortFailure> RecordingAudio::applyEndingOn(
    const api::AudioProfileView& profile, api::SourceAfter after)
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
    const auto applied = audio_.applyEndingOn(unrouted, after);
    if (!applied) {
        return applied;
    }
    if (moved) {
        desk_.volumeChosen(profile.master.leftDb);
    }
    return askAnother(desk_, after.source, now->source);
}

// uses-cert: stamp GOLD 8BA5-B8A6-3FC6-D86F
RecordingMixer::RecordingMixer(api::IMixer& mixer,
                               ListenerDesk& desk) noexcept
    : mixer_(mixer), desk_(desk)
{
}

// uses-cert: stamp GOLD 689C-2AF2-2408-1F6C
api::MixerView RecordingMixer::view() const
{
    return mixer_.view();
}

// uses-cert: stamp GOLD FC16-6254-B458-2083
std::expected<void, dsp::MixerRefusal> RecordingMixer::apply(
    std::span<const dsp::MixerChange> changes)
{
    const auto wanted = speakerLevelOf(changes);
    const bool moved = wanted && !speakerAt(*wanted);
    if (moved) {
        desk_.takeVolume();
    }
    const auto applied = mixer_.apply(changes);
    // A refusal leaves made what came before it: the speaker tells.
    if (moved && (applied || speakerAt(*wanted))) {
        desk_.volumeChosen(decibelsOf(*wanted));
    }
    return applied;
}

// uses-cert: stamp GOLD ED33-931B-2C28-8E6C
bool RecordingMixer::speakerAt(core::Level<core::ddB> level) const
{
    const auto state = mixer_.view().state;
    return state.output(dsp::MixerOutput::BtSpeaker).level.value() == level;
}

// uses-cert: stamp GOLD E98C-7408-1FFB-9D70
ListenerPorts::ListenerPorts(const ListenerPortParts& parts) noexcept
    : desk(parts.services.listening.selector,
           parts.services.library.playback, parts.services.listening.ramp,
           parts.clock),
      tuner(parts.tuner, desk),
      audio(parts.audio, desk),
      mixer(parts.mixer, desk)
{
}

}  // namespace firmware
