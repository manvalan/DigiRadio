// uses-cert: stamp-file GOLD AF51-0A59-8FE6-71A9
/// @file
/// Routes a source of the services to the DSP selector.

#include "dsp_ports/source_route_adapter.hpp"

#include <array>
#include <utility>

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

/// The failures of a held sound, in the order of the Held errors.
constexpr std::array kHeldSources{svc::SourceError::HeldStopping,
    svc::SourceError::HeldSleepFade, svc::SourceError::HeldDspDownload,
    svc::SourceError::HeldOta, svc::SourceError::HeldRestart};

static_assert(kHeldSources.size()
                  == std::to_underlying(dsp::DspError::HeldRestart)
                      - std::to_underlying(dsp::DspError::HeldStopping) + 1,
              "every held error needs its failure");

/// What the services are told about a failed route.
// uses-cert: stamp GOLD C518-4B35-2F37-3B8D
svc::SourceError routeError(dsp::DspError cause)
{
    if (cause == dsp::DspError::NotPowered) {
        return svc::SourceError::AnalogOff;
    }
    if (cause < dsp::DspError::HeldStopping) {
        return svc::SourceError::RouteFailed;
    }
    return kHeldSources.at(std::to_underlying(cause)
        - std::to_underlying(dsp::DspError::HeldStopping));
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
