// uses-cert: stamp-file GOLD F2FC-3FB7-E5E2-4386
/// @file
/// Mute of the services over the DSP source mute.

#include "dsp_ports/mute_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 3B71-E4E0-F053-6969
std::expected<void, svc::SourceError> MuteAdapter::mute()
{
    return send(dsp::Mute{}, svc::SourceError::MuteFailed);
}

// uses-cert: stamp GOLD 2874-2E08-ED59-3D2C
std::expected<void, svc::SourceError> MuteAdapter::unmute()
{
    return send(dsp::Unmute{}, svc::SourceError::UnmuteFailed);
}

/// Carries out the command; a missing supply is told apart from the rest.
// uses-cert: stamp GOLD EDD3-D8E0-94C5-C6C1
std::expected<void, svc::SourceError> MuteAdapter::send(
    dsp::AudioCommand command, svc::SourceError otherwise)
{
    return carryOut(mailbox_, command, kSwitchCommandTimeout)
        .transform_error([otherwise](dsp::DspError cause) {
            return cause == dsp::DspError::NotPowered
                ? svc::SourceError::AnalogOff
                : otherwise;
        });
}

}  // namespace dsp_ports
