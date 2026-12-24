// uses-cert: stamp-file GOLD D3F6-09BA-560C-7F71
/// @file
/// Names of the mixer.

#include "dsp/mixer_names.hpp"

namespace dsp {

// uses-cert: stamp GOLD 91D9-26EC-C5EE-4EE3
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

// uses-cert: stamp GOLD 2D69-D757-9B74-01E2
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

// uses-cert: stamp GOLD F913-D490-DE44-7C50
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

// uses-cert: stamp GOLD F93D-D6D4-7991-7EA7
std::string_view nameOf(LevelKind kind)
{
    return kind == LevelKind::Variable ? "variable" : "fixed";
}

// uses-cert: stamp GOLD B586-03D7-EC6B-9EBA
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
