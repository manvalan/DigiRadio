// uses-cert: stamp-file GOLD 2FE4-3E85-D815-D2B9
/// @file
/// Names of the mixer.

#include "dsp/mixer_names.hpp"

namespace dsp {

// uses-cert: stamp GOLD 1426-7A35-F1C9-0B98
std::string_view nameOf(MixerRefusal refusal)
{
    switch (refusal) {
    case MixerRefusal::FixedLevel:
        return "fixed_level";
    case MixerRefusal::NoMute:
        return "no_mute";
    case MixerRefusal::OutOfRange:
        return "out_of_range";
    case MixerRefusal::AnalogOff:
        return "analog_off";
    case MixerRefusal::Busy:
        break;
    }
    return "busy";
}

// uses-cert: stamp GOLD 8031-2953-F017-947C
std::string_view nameOf(MixerInput input)
{
    switch (input) {
    case MixerInput::Radio:
        return "radio";
    case MixerInput::Bluetooth:
        return "bluetooth";
    case MixerInput::Esp32:
        break;
    }
    return "esp32";
}

// uses-cert: stamp GOLD 9691-E931-DC8B-CCCC
std::string_view nameOf(MixerOutput output)
{
    switch (output) {
    case MixerOutput::BtSpeaker:
        return "bt_speaker";
    case MixerOutput::Toslink:
        return "toslink";
    case MixerOutput::Esp32:
        break;
    }
    return "esp32";
}

// uses-cert: stamp GOLD C489-6126-0F31-9FDE
std::string_view nameOf(LevelKind kind)
{
    return kind == LevelKind::Variable ? "variable" : "fixed";
}

// uses-cert: stamp GOLD C1BA-C35A-A562-4BF3
std::string_view nameOf(MuteKind kind)
{
    switch (kind) {
    case MuteKind::Ramped:
        return "ramped";
    case MuteKind::Stored:
        return "stored";
    case MuteKind::Unavailable:
        break;
    }
    return "unavailable";
}

}  // namespace dsp
