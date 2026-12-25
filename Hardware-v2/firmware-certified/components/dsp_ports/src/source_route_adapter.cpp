// uses-cert: stamp-file GOLD 0ADC-1F0E-E867-693F
/// @file
/// Routes a source of the services to the DSP selector.

#include "dsp_ports/source_route_adapter.hpp"

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// Selector input that carries the source; the tuner is the radio input.
// uses-cert: stamp GOLD 4A09-90FC-1477-1850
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
// uses-cert: stamp GOLD A3BB-6E83-B38B-DDD0
svc::SourceError routeError(dsp::DspError cause)
{
    return cause == dsp::DspError::NotPowered
        ? svc::SourceError::AnalogOff
        : svc::SourceError::RouteFailed;
}

}  // namespace

// uses-cert: stamp GOLD 78E2-77CA-8342-8F0D
std::expected<void, svc::SourceError> SourceRouteAdapter::route(
    svc::AudioSource source)
{
    return carryOut(mailbox_, dsp::SetSourceIndex{inputOf(source)},
                    kRouteCommandTimeout)
        .transform_error(routeError);
}

}  // namespace dsp_ports
