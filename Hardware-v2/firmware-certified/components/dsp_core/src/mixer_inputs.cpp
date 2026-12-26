// uses-cert: stamp-file GOLD 75B6-0213-386E-3531
/// @file
/// Inputs of the mixer, of the trims and of the selector.

#include "dsp/mixer_inputs.hpp"

namespace dsp {

// uses-cert: stamp GOLD 91B5-72E3-AE6B-08CF
TrimInput trimInputOf(MixerInput input)
{
    switch (input) {
    case MixerInput::Bluetooth:
        return TrimInput::Bluetooth;
    case MixerInput::Esp32:
        return TrimInput::Esp32;
    case MixerInput::Radio:
        break;
    }
    return TrimInput::Radio;
}

// uses-cert: stamp GOLD 2221-A6FD-0DB3-7F6D
SourceIndex sourceIndexOf(MixerInput input)
{
    switch (input) {
    case MixerInput::Bluetooth:
        return SourceIndex::Bluetooth;
    case MixerInput::Esp32:
        return SourceIndex::Esp32;
    case MixerInput::Radio:
        break;
    }
    return SourceIndex::Radio;
}

// uses-cert: stamp GOLD AF0A-F7B8-B1D2-ECF4
std::optional<MixerInput> mixerInputOf(SourceIndex source)
{
    switch (source) {
    case SourceIndex::Radio:
        return MixerInput::Radio;
    case SourceIndex::Bluetooth:
        return MixerInput::Bluetooth;
    case SourceIndex::Esp32:
        return MixerInput::Esp32;
    case SourceIndex::Beep:
        break;
    }
    return std::nullopt;
}

}  // namespace dsp
