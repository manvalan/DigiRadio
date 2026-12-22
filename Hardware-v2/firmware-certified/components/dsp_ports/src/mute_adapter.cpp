// uses-cert: stamp-file GOLD B07A-376B-60C8-0AB5
/// @file
/// Mute of the services over the DSP source mute.

#include "dsp_ports/mute_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD B0DF-8A9A-7709-69F5
std::expected<void, svc::SourceError> MuteAdapter::mute()
{
    return send(dsp::Mute{}, svc::SourceError::MuteFailed);
}

// uses-cert: stamp GOLD EC28-FCEE-3F3E-B739
std::expected<void, svc::SourceError> MuteAdapter::unmute()
{
    return send(dsp::Unmute{}, svc::SourceError::UnmuteFailed);
}

/// Carries out the command; a missing supply is told apart from the rest.
// uses-cert: stamp GOLD 1107-A2BE-0D64-D649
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
