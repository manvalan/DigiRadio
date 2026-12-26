// uses-cert: stamp-file GOLD 84FB-EAE8-F132-26B3
/// @file
/// The changes one request asks of a v6 scene. They live in
/// dsp::mixer::scene, apart from the changes of program v5.1.
#pragma once

#include <variant>

#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp::mixer::scene {

/// Move the level of an input.
// uses-cert: stamp GOLD F538-EC89-4C56-7E72
struct SetInputLevel {
    /// The strip.
    MixerInput input;
    /// Wanted gain.
    ChannelGain level;
};

/// Mute or let through an input.
// uses-cert: stamp GOLD 84E2-AF85-2686-3833
struct SetInputMute {
    /// The strip.
    MixerInput input;
    /// Wanted state.
    MuteState mute;
};

/// Move the level of an output.
// uses-cert: stamp GOLD 7EED-4C7A-5590-39C9
struct SetOutputLevel {
    /// The strip.
    MixerOutput output;
    /// Wanted gain.
    ChannelGain level;
};

/// Mute or let through an output.
// uses-cert: stamp GOLD 245E-D137-1BD4-E04F
struct SetOutputMute {
    /// The strip.
    MixerOutput output;
    /// Wanted state.
    MuteState mute;
};

/// Route the input channels of an output.
// uses-cert: stamp GOLD 9338-E08C-E32F-1127
struct SetOutputRouting {
    /// The strip.
    MixerOutput output;
    /// Wanted routing.
    StereoRouting routing;
};

/// Power an output on or off; only the optical one can be off.
// uses-cert: stamp GOLD D2C3-FB46-6F3A-3E39
struct SetOutputPower {
    /// The strip.
    MixerOutput output;
    /// Wanted power.
    OutputPower power;
};

/// One change of a scene.
using SceneChange = std::variant<SetInputLevel, SetInputMute, SetOutputLevel,
    SetOutputMute, SetOutputRouting, SetOutputPower>;

}  // namespace dsp::mixer::scene
