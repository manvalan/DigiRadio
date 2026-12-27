// uses-cert: stamp-file GOLD 509D-40C1-BF27-4D48
/// @file
/// Audio control of the HTTP layer over the DSP task.

#include "dsp_ports/audio_control_adapter.hpp"

#include <chrono>

#include "api/api_constants.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/profile_mapping.hpp"

namespace dsp_ports {

namespace {

/// Whether a profile leaves the levels as they are: it repeats them, or has
/// both at zero, as igiRadio sends every profile; it sets the levels through
/// their own routes.
// uses-cert: stamp GOLD 40DB-59C5-5020-2B72
bool keepsLevels(const api::EnhancementsView& asked,
                 const api::EnhancementsView& shown)
{
    const bool none = asked.stereoLevel == 0 && asked.bassLevel == 0;
    const bool same = asked.stereoLevel == shown.stereoLevel
        && asked.bassLevel == shown.bassLevel;
    return none || same;
}

}  // namespace

static_assert(kCurveCommandTimeout + kProfileSameSourceConfirmTimeout
                      + kVolumeTimeout
                  <= kProfileApplyBound,
              "apply that keeps the source must end within its bound");
static_assert(kCurveCommandTimeout + kNoConfirmTimeout
                      + kRouteCommandTimeout + kVolumeTimeout
                  <= kProfileApplyBound,
              "apply that changes the source must end within its bound");

std::expected<api::AudioProfileView, api::PortFailure>
// uses-cert: stamp GOLD B3AB-CFD4-1C1A-A817
AudioControlAdapter::profile() const
{
    return current().and_then([this](const dsp::AudioSettings& now) {
        return soundNow().transform([this, &now](const SoundView& sound) {
            return profileOf(now, chosen_.current(), sound);
        });
    });
}

// uses-cert: stamp GOLD 02C6-4133-41C3-73CA
std::expected<void, api::PortFailure> AudioControlAdapter::apply(
    const api::AudioProfileView& profile)
{
    if (!canApply(profile.master)) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    // Read once: the patience and the selector command must agree.
    const SourceRoute route{inputOf(shownSource(chosen_.current())),
                            inputOf(profile.source)};
    // The chip is asked for first: without it not even the sound is sent.
    return current()
        .and_then([this, &profile, route](const dsp::AudioSettings&) {
            return applySound(profile, confirmPatienceFor(route))
                .and_then([this, route] { return select(route); });
        })
        .and_then([this, &profile] {
            return send(dsp::SetVolumeDb{profile.master.leftDb},
                        kVolumeTimeout);
        });
}

/// The audio last published, or why the app cannot have it.
std::expected<dsp::AudioSettings, api::PortFailure>
// uses-cert: stamp GOLD 8DC0-D5CC-3C6F-E539
AudioControlAdapter::current() const
{
    const dsp::DspSnapshot status = snapshot_.latest();
    if (status.state == dsp::DspState::AnalogOff) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    if (status.state != dsp::DspState::Running) {
        return std::unexpected(api::PortFailure::NotBooted);
    }
    if (!status.audio) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return *status.audio;
}

/// The sound section's bands with the levels the chip was last read to
/// hold; Unavailable when they are not known.
// uses-cert: stamp GOLD 74D5-4B43-1AD2-BA7A
std::expected<SoundView, api::PortFailure> AudioControlAdapter::soundNow()
    const
{
    const auto levels = snapshot_.latest().enhancements;
    if (!levels) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return sound_.current().transform([&levels](SoundView sound) {
        sound.enhancements = {
            static_cast<std::uint8_t>(levels->stereo.percent()),
            static_cast<std::uint8_t>(levels->bass.percent())};
        return sound;
    });
}

/// Levels other than those shown or zero are Rejected and the chip's stay;
/// the bands are the sound section's to accept.
// uses-cert: stamp GOLD 8889-A2C2-E310-00B5
std::expected<void, api::PortFailure> AudioControlAdapter::applySound(
    const api::AudioProfileView& profile, std::chrono::milliseconds patience)
{
    const auto shown = soundNow();
    if (!shown) {
        return std::unexpected(shown.error());
    }
    if (!keepsLevels(profile.enhancements, shown->enhancements)) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return sound_.current().and_then(
        [this, &profile, patience](const SoundView& own) {
            return sound_.apply({profile.eq, own.enhancements}, patience);
        });
}

/// Sends the selector command only when the profile asks for another input
/// than the chosen one's.
// uses-cert: stamp GOLD 56E4-8399-AF6B-C02A
std::expected<void, api::PortFailure> AudioControlAdapter::select(
    const SourceRoute& route)
{
    if (!route.changes()) {
        return {};
    }
    return send(dsp::SetSourceIndex{route.to}, kRouteCommandTimeout);
}

/// Carries out one command and translates its failure.
// uses-cert: stamp GOLD BCC8-5812-7D82-666F
std::expected<void, api::PortFailure> AudioControlAdapter::send(
    dsp::AudioCommand command, std::chrono::milliseconds wait)
{
    return carryOut(mailbox_, command, wait)
        .transform_error(portFailureOf);
}

}  // namespace dsp_ports
