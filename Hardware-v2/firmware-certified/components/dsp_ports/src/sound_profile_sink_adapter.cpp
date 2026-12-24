// uses-cert: stamp-file GOLD 52C6-56F5-899B-F9ED
/// @file
/// The sound profile of a source over the DSP task.

#include "dsp_ports/sound_profile_sink_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/source_sound_mapping.hpp"

namespace dsp_ports {

static_assert(kProfileCommandTimeout < kProfileReplyBound,
              "the sink must answer within the time the selector allows");

// uses-cert: stamp GOLD 716C-40E5-AFB6-BF96
std::expected<void, svc::SinkError> SoundProfileSinkAdapter::apply(
    svc::ProfiledSource source, const core::SoundProfile& profile)
{
    return ready()
        .and_then([source, &profile] {
            return sourceSoundOf(source, profile);
        })
        .and_then([this](const dsp::ApplySourceSound& command) {
            return send(command);
        });
}

/// Whether the last status lets a command be carried out.
// uses-cert: stamp GOLD 146D-EADD-F0D4-B737
std::expected<void, svc::SinkError> SoundProfileSinkAdapter::ready() const
{
    const dsp::DspState state = snapshot_.latest().state;
    if (state == dsp::DspState::AnalogOff) {
        return std::unexpected(svc::SinkError::AnalogOff);
    }
    if (state != dsp::DspState::Running) {
        return std::unexpected(svc::SinkError::NotReady);
    }
    return {};
}

/// Carries out the command and translates its failure.
// uses-cert: stamp GOLD 966D-2152-EFAB-72C5
std::expected<void, svc::SinkError> SoundProfileSinkAdapter::send(
    const dsp::ApplySourceSound& command)
{
    return carryOut(mailbox_, command, kProfileCommandTimeout)
        .transform_error([this](dsp::DspError cause) {
            return failureOf(cause);
        });
}

/// The DSP task answers Unhealthy to what waits when it stops running, so
/// the status says which of the two it was.
// uses-cert: stamp GOLD A055-FC7B-16B2-C9E2
svc::SinkError SoundProfileSinkAdapter::failureOf(dsp::DspError cause) const
{
    if (cause == dsp::DspError::Unhealthy) {
        const auto running = ready();
        if (!running) {
            return running.error();
        }
    }
    return sinkErrorOf(cause);
}

}  // namespace dsp_ports
