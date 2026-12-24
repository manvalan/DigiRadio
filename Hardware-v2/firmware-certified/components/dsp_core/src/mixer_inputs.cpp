// uses-cert: stamp-file GOLD 319F-1814-4225-3654
/// @file
/// Inputs of the mixer, of the trims and of the selector.

#include "dsp/mixer_inputs.hpp"

namespace dsp {

// uses-cert: stamp GOLD F080-A1A8-B866-DEE4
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

// uses-cert: stamp GOLD E8F2-EDD9-F6F1-295E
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

// uses-cert: stamp GOLD 87A3-89E5-7B82-3299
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
