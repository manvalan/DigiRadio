// uses-cert: stamp-file GOLD B0F3-4545-473C-8F97
/// @file
/// Mute of the services over the DSP source mute.

#include "dsp_ports/mute_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/held_errors.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 5E49-2BC6-AAEE-A555
std::expected<void, svc::SourceError> MuteAdapter::mute()
{
    return send(dsp::Mute{}, svc::SourceError::MuteFailed);
}

// uses-cert: stamp GOLD 395B-5723-B4FB-DFED
std::expected<void, svc::SourceError> MuteAdapter::unmute()
{
    return send(dsp::Unmute{}, svc::SourceError::UnmuteFailed);
}

/// Carries out the command; a missing supply and a held sound are told
/// apart from the rest.
// uses-cert: stamp GOLD 255A-2CFF-E439-304F
std::expected<void, svc::SourceError> MuteAdapter::send(
    dsp::AudioCommand command, svc::SourceError otherwise)
{
    return carryOut(mailbox_, command, mixerCommandWait(command))
        .transform_error([otherwise](dsp::DspError cause) {
            if (cause == dsp::DspError::NotPowered) {
                return svc::SourceError::AnalogOff;
            }
            return heldSourceErrorOf(cause).value_or(otherwise);
        });
}

}  // namespace dsp_ports
