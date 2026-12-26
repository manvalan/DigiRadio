// uses-cert: stamp-file GOLD 9679-8967-7A7A-CFB1
/// @file
/// Routes a source of the services to the DSP selector.

#include "dsp_ports/source_route_adapter.hpp"

#include <array>
#include <utility>

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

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

/// The failures of a held sound, in the order of the Held errors.
constexpr std::array kHeldSources{svc::SourceError::HeldStopping,
    svc::SourceError::HeldSleepFade, svc::SourceError::HeldDspDownload,
    svc::SourceError::HeldOta, svc::SourceError::HeldRestart,
    svc::SourceError::HeldStandby};

static_assert(kHeldSources.size()
                  == std::to_underlying(dsp::DspError::HeldStandby)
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

// uses-cert: stamp GOLD B74E-BD1A-096E-91FD
std::expected<void, svc::SourceError> SourceRouteAdapter::route(
    svc::AudioSource source)
{
    return carryOut(mailbox_, dsp::SetSourceIndex{dspSourceOf(source)},
                    kRouteCommandTimeout)
        .transform_error(routeError);
}

}  // namespace dsp_ports
