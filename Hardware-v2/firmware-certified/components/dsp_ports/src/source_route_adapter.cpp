// uses-cert: stamp-file GOLD B9A8-AA5B-F7B7-CCCC
/// @file
/// Routes a source of the services to the DSP selector.

#include "dsp_ports/source_route_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/held_errors.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 2439-EEA8-6894-5972
dsp::SourceIndex dspSourceOf(svc::AudioSource source)
{
    switch (source) {
    case svc::AudioSource::Bluetooth:
        return dsp::SourceIndex::Bluetooth;
    case svc::AudioSource::Esp32:
        return dsp::SourceIndex::Esp32;
    case svc::AudioSource::Beep:
        return dsp::SourceIndex::Beep;
    case svc::AudioSource::Fm:
    case svc::AudioSource::Dab:
        break;
    }
    return dsp::SourceIndex::Radio;
}

namespace {

/// What the services are told about a failed route.
// uses-cert: stamp GOLD 1AA6-BFBF-F6F1-892D
svc::SourceError routeError(dsp::DspError cause)
{
    if (cause == dsp::DspError::NotPowered) {
        return svc::SourceError::AnalogOff;
    }
    return heldSourceErrorOf(cause).value_or(svc::SourceError::RouteFailed);
}

}  // namespace

// uses-cert: stamp GOLD B74E-BD1A-096E-91FD
std::expected<void, svc::SourceError> SourceRouteAdapter::route(
    svc::AudioSource source)
{
    return carryOut(mailbox_, dsp::SetSourceIndex{dspSourceOf(source)},
                    kRouteCommandTimeout)
        .transform_error(routeError);
}

}  // namespace dsp_ports
