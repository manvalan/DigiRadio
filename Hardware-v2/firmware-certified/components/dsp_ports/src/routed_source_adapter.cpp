// uses-cert: stamp-file GOLD CB8E-CC78-06A8-F5FD
/// @file
/// The routed input, read from the status the DSP task publishes.

#include "dsp_ports/routed_source_adapter.hpp"

namespace dsp_ports {

namespace {

/// Input the services know a selector index by.
// uses-cert: stamp GOLD 939D-C2FC-4003-FE73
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
// uses-cert: stamp GOLD C845-1706-198F-8E7A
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
