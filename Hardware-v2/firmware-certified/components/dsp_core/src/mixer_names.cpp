// uses-cert: stamp-file GOLD 4F93-026C-A6E8-EE67
/// @file
/// Names of the mixer.

#include "dsp/mixer_names.hpp"

#include <array>
#include <utility>

namespace dsp {

namespace {

/// In the order of MixerRefusal; a held sound has one name here, its reason
/// is told by the answer of the held sound.
constexpr std::array kRefusalNames{
    std::string_view{"fixed_level"}, std::string_view{"no_mute"},
    std::string_view{"out_of_range"}, std::string_view{"analog_off"},
    std::string_view{"busy"}, std::string_view{"sound_held"},
    std::string_view{"sound_held"}, std::string_view{"sound_held"},
    std::string_view{"sound_held"}, std::string_view{"sound_held"},
    std::string_view{"sound_held"}};

static_assert(kRefusalNames.size()
                  == std::to_underlying(MixerRefusal::HeldStandby) + 1,
              "every refusal needs its name");

}  // namespace

// uses-cert: stamp GOLD 92D6-A074-71CC-9D45
std::string_view nameOf(MixerRefusal refusal)
{
    return kRefusalNames.at(std::to_underlying(refusal));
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
