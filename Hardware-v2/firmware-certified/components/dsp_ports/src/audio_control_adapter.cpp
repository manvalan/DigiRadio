// uses-cert: stamp-file GOLD 1B25-01AE-9BA4-FD22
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
// uses-cert: stamp GOLD 4917-C5F4-6230-7A7D
AudioControlAdapter::profile() const
{
    return current().and_then(profileOf);
}

// uses-cert: stamp GOLD 9F5C-4E03-FC18-A00D
std::expected<void, api::PortFailure> AudioControlAdapter::apply(
    const api::AudioProfileView& profile)
{
    if (!canApply(profile)) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return current()
        .and_then([this, &profile](const dsp::AudioSettings& now) {
            return select(now.source, inputOf(profile.source));
        })
        .and_then([this, &profile] {
            return send(dsp::SetVolumeDb{profile.master.leftDb});
        });
}

/// The audio last published, or why the app cannot have it.
std::expected<dsp::AudioSettings, api::PortFailure>
// uses-cert: stamp GOLD 3BE5-7E04-D7C7-1133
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

/// Sends the selector command only when the input changes.
// uses-cert: stamp GOLD 018C-ACF0-241A-3DE9
std::expected<void, api::PortFailure> AudioControlAdapter::select(
    dsp::SourceIndex from, dsp::SourceIndex to)
{
    if (from == to) {
        return {};
    }
    return send(dsp::SetSourceIndex{to});
}

/// Carries out one command and translates its failure.
// uses-cert: stamp GOLD 2DC5-AD6F-CB8E-5789
std::expected<void, api::PortFailure> AudioControlAdapter::send(
    dsp::AudioCommand command)
{
    return carryOut(mailbox_, command).transform_error(portFailureOf);
}

}  // namespace dsp_ports
