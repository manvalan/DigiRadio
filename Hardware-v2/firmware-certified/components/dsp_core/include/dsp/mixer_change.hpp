// uses-cert: stamp-file GOLD 5F00-610E-BE62-426C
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
// uses-cert: stamp GOLD 1A6B-DE55-8FD1-6AF6
struct SetInputLevel {
    /// The strip.
    MixerInput input;
    /// Wanted level.
    core::Level<core::ddB> level;
};

/// Mute or let through an input.
// uses-cert: stamp GOLD FC6E-2834-788A-5B07
struct SetInputMute {
    /// The strip.
    MixerInput input;
    /// Wanted state.
    MuteState mute;
};

/// Move the level of an output.
// uses-cert: stamp GOLD 719E-7527-A582-DB20
struct SetOutputLevel {
    /// The strip.
    MixerOutput output;
    /// Wanted level.
    core::Level<core::ddB> level;
};

/// Mute or let through an output.
// uses-cert: stamp GOLD 1F09-92F9-C01F-BEE2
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
