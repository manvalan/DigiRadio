// uses-cert: stamp-file GOLD 48FB-3D78-400D-3F14
/// @file
/// The routed input, read from the status the DSP task publishes.

#include "dsp_ports/routed_source_adapter.hpp"

namespace dsp_ports {

namespace {

/// Input the services know a selector index by.
// uses-cert: stamp GOLD 0564-A9A2-338A-19B9
RoutedInput routedOf(dsp::SourceIndex index)
{
    switch (index) {
    case dsp::SourceIndex::Bluetooth:
        return RoutedInput::Bluetooth;
    case dsp::SourceIndex::Beep:
        return RoutedInput::Beep;
    case dsp::SourceIndex::Esp32:
        return RoutedInput::Esp32;
    case dsp::SourceIndex::Radio:
        break;
    }
    return RoutedInput::Tuner;
}

}  // namespace

std::expected<RoutedInput, svc::SourceError>
// uses-cert: stamp GOLD C760-A3D1-7963-AE04
RoutedSourceAdapter::routedInput() const
{
    const dsp::DspSnapshot status = snapshot_.latest();
    if (!status.audio) {
        return std::unexpected(status.audio.error() == dsp::DspError::NotPowered
            ? svc::SourceError::AnalogOff
            : svc::SourceError::RouteFailed);
    }
    return routedOf(status.audio->source);
}

}  // namespace dsp_ports
