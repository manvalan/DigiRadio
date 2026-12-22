// uses-cert: stamp-file GOLD 05ED-A061-E34C-6AEC
/// @file
/// Routes a source of the services to the DSP selector.

#include "dsp_ports/source_route_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// Selector input that carries the source; the tuner is the radio input.
// uses-cert: stamp GOLD 3696-DDA9-F868-0017
dsp::SourceIndex inputOf(svc::AudioSource source)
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

/// What the services are told about a failed route.
// uses-cert: stamp GOLD 03CF-F73E-26F9-6FF0
svc::SourceError routeError(dsp::DspError cause)
{
    return cause == dsp::DspError::NotPowered
        ? svc::SourceError::AnalogOff
        : svc::SourceError::RouteFailed;
}

}  // namespace

// uses-cert: stamp GOLD B498-0276-868D-36EE
std::expected<void, svc::SourceError> SourceRouteAdapter::route(
    svc::AudioSource source)
{
    return carryOut(mailbox_, dsp::SetSourceIndex{inputOf(source)},
                    kSwitchCommandTimeout)
        .transform_error(routeError);
}

}  // namespace dsp_ports
