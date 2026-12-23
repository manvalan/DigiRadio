// uses-cert: stamp-file GOLD D1BA-501E-6E3C-82A2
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
// uses-cert: stamp GOLD D320-0C53-DFF8-FE18
bool keepsLevels(const api::EnhancementsView& asked,
                 const api::EnhancementsView& shown)
{
    const bool none = asked.stereoLevel == 0 && asked.bassLevel == 0;
    const bool same = asked.stereoLevel == shown.stereoLevel
        && asked.bassLevel == shown.bassLevel;
    return none || same;
}

}  // namespace

static_assert(kSoundCommandTimeout + kCommandTimeout + kCommandTimeout
                  < std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "apply must answer within the reply time of the port");

std::expected<api::AudioProfileView, api::PortFailure>
// uses-cert: stamp GOLD C997-A303-CF6B-C0EB
AudioControlAdapter::profile() const
{
    return runningAudio(snapshot_.latest())
        .and_then([this](const dsp::AudioSettings& now) {
            return soundNow().and_then([&now](const SoundView& sound) {
                return profileOf(now, sound);
            });
        });
}

// uses-cert: stamp GOLD 3BC2-0C74-7C0E-B99A
std::expected<void, api::PortFailure> AudioControlAdapter::apply(
    const api::AudioProfileView& profile)
{
    if (!canApply(profile.master)) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    // The chip is asked for first: without it not even the sound is sent.
    return runningAudio(snapshot_.latest())
        .and_then([this, &profile](const dsp::AudioSettings& now) {
            return applySound(profile).and_then([this, &now, &profile] {
                return select(now.source, inputOf(profile.source));
            });
        })
        .and_then([this, &profile] {
            return send(dsp::SetVolumeDb{profile.master.leftDb});
        });
}

/// The sound section's bands with the levels the chip was last read to
/// hold; Unavailable when they are not known.
// uses-cert: stamp GOLD 02AF-37DB-56AF-49F2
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
// uses-cert: stamp GOLD A735-6821-FAE2-66CA
std::expected<void, api::PortFailure> AudioControlAdapter::applySound(
    const api::AudioProfileView& profile)
{
    const auto shown = soundNow();
    if (!shown) {
        return std::unexpected(shown.error());
    }
    if (!keepsLevels(profile.enhancements, shown->enhancements)) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return sound_.current().and_then(
        [this, &profile](const SoundView& own) {
            return sound_.apply({profile.eq, own.enhancements});
        });
}

/// Sends the selector command only when the input changes.
// uses-cert: stamp GOLD 7A2D-38C7-69C6-9240
std::expected<void, api::PortFailure> AudioControlAdapter::select(
    dsp::SourceIndex from, dsp::SourceIndex to)
{
    if (from == to) {
        return {};
    }
    return send(dsp::SetSourceIndex{to});
}

/// Carries out one command and translates its failure.
// uses-cert: stamp GOLD 2D9B-F24B-0619-4AB2
std::expected<void, api::PortFailure> AudioControlAdapter::send(
    dsp::AudioCommand command)
{
    return carryOut(mailbox_, command, kCommandTimeout)
        .transform_error(portFailureOf);
}

}  // namespace dsp_ports
