// uses-cert: stamp-file GOLD 9ABC-B2B9-1725-DB7F
/// @file
/// Audio control of the HTTP layer over the DSP task.

#include "dsp_ports/audio_control_adapter.hpp"

#include <chrono>

#include "api/api_constants.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/profile_mapping.hpp"

namespace dsp_ports {

static_assert(kCommandTimeout + kCommandTimeout
                  < std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "apply must answer within the reply time of the port");

std::expected<api::AudioProfileView, api::PortFailure>
// uses-cert: stamp GOLD 53E0-C12D-2382-E1DA
AudioControlAdapter::profile() const
{
    return current().and_then([this](const dsp::AudioSettings& now) {
        return soundNow().and_then([&now](const SoundView& sound) {
            return profileOf(now, sound);
        });
    });
}

// uses-cert: stamp GOLD B2CB-F7EF-1CCE-A607
std::expected<void, api::PortFailure> AudioControlAdapter::apply(
    const api::AudioProfileView& profile)
{
    if (!canApply(profile.master)) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return applySound(profile)
        .and_then([this] { return current(); })
        .and_then([this, &profile](const dsp::AudioSettings& now) {
            return select(now.source, inputOf(profile.source));
        })
        .and_then([this, &profile] {
            return send(dsp::SetVolumeDb{profile.master.leftDb});
        });
}

/// The audio last published, or why the app cannot have it.
std::expected<dsp::AudioSettings, api::PortFailure>
// uses-cert: stamp GOLD 462C-AB8B-39F8-267D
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
// uses-cert: stamp GOLD 7DB0-5CB8-6B9E-BFD2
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

/// Levels other than those shown are Rejected; the bands are the sound
/// section's to accept.
// uses-cert: stamp GOLD 0CE6-EA7D-44D5-7A72
std::expected<void, api::PortFailure> AudioControlAdapter::applySound(
    const api::AudioProfileView& profile)
{
    const auto shown = soundNow();
    if (!shown) {
        return std::unexpected(shown.error());
    }
    if (shown->enhancements.stereoLevel != profile.enhancements.stereoLevel
        || shown->enhancements.bassLevel != profile.enhancements.bassLevel) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return sound_.current().and_then(
        [this, &profile](const SoundView& own) {
            return sound_.apply({profile.eq, own.enhancements});
        });
}

/// Sends the selector command only when the input changes.
// uses-cert: stamp GOLD 80CE-60A0-D643-303D
std::expected<void, api::PortFailure> AudioControlAdapter::select(
    dsp::SourceIndex from, dsp::SourceIndex to)
{
    if (from == to) {
        return {};
    }
    return send(dsp::SetSourceIndex{to});
}

/// Carries out one command and translates its failure.
// uses-cert: stamp GOLD E37D-AE4C-312A-E794
std::expected<void, api::PortFailure> AudioControlAdapter::send(
    dsp::AudioCommand command)
{
    return carryOut(mailbox_, command).transform_error(portFailureOf);
}

}  // namespace dsp_ports
