// uses-cert: stamp-file GOLD FFB4-5865-576A-C8CC
/// @file
/// The changes one request asks of the mixer.
#pragma once

#include <variant>

#include "core/quantity.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// The changes. Their levels are not checked yet: the rules do it.
namespace mixer {

/// Move the level of an input.
// uses-cert: stamp GOLD A0A2-364B-FD0C-53BE
struct SetInputLevel {
    /// The strip.
    MixerInput input;
    /// Wanted level.
    core::Level<core::ddB> level;
};

/// Mute or let through an input.
// uses-cert: stamp GOLD 59EC-BB8F-25DB-4CB5
struct SetInputMute {
    /// The strip.
    MixerInput input;
    /// Wanted state.
    MuteState mute;
};

/// Move the level of an output.
// uses-cert: stamp GOLD 5416-8ADD-62BE-0D78
struct SetOutputLevel {
    /// The strip.
    MixerOutput output;
    /// Wanted level.
    core::Level<core::ddB> level;
};

/// Mute or let through an output.
// uses-cert: stamp GOLD 0C08-B20B-5DC3-CEA0
struct SetOutputMute {
    /// The strip.
    MixerOutput output;
    /// Wanted state.
    MuteState mute;
};

}  // namespace mixer

/// One change of the mixer.
using MixerChange = std::variant<mixer::SetInputLevel, mixer::SetInputMute,
    mixer::SetOutputLevel, mixer::SetOutputMute>;

}  // namespace dsp
