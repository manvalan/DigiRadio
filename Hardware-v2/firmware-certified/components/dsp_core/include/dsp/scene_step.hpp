// uses-cert: stamp-file GOLD 4C2B-2A18-767E-8575
/// @file
/// The steps that move the program from one v6 scene to another.
#pragma once

#include <variant>

#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/routing_matrix.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp::mixer::scene {

/// Write the room kept ahead of the sum.
// uses-cert: stamp GOLD C4DE-B7E2-124A-A619
struct WriteHeadroom {
    /// The room.
    Headroom headroom;

    /// Same step.
    [[nodiscard]] bool operator==(const WriteHeadroom&) const = default;
};

/// Write the gain of an input.
// uses-cert: stamp GOLD 7B36-85A2-A3B4-AC10
struct WriteInputLevel {
    /// The strip.
    MixerInput input;
    /// Its gain.
    ChannelGain level;

    /// Same step.
    [[nodiscard]] bool operator==(const WriteInputLevel&) const = default;
};

/// Write the mute of an input.
// uses-cert: stamp GOLD 20E7-59D4-BF06-BAC9
struct WriteInputMute {
    /// The strip.
    MixerInput input;
    /// Its mute.
    MuteState mute;

    /// Same step.
    [[nodiscard]] bool operator==(const WriteInputMute&) const = default;
};

/// Write the gain of an output.
// uses-cert: stamp GOLD 8458-75E2-E27F-F151
struct WriteOutputLevel {
    /// The strip.
    MixerOutput output;
    /// Its gain.
    ChannelGain level;

    /// Same step.
    [[nodiscard]] bool operator==(const WriteOutputLevel&) const = default;
};

/// Write the mute of an output.
// uses-cert: stamp GOLD 948D-AD0D-1CB0-6C38
struct WriteOutputMute {
    /// The strip.
    MixerOutput output;
    /// Its mute.
    MuteState mute;

    /// Same step.
    [[nodiscard]] bool operator==(const WriteOutputMute&) const = default;
};

/// Write the cross gains of an output.
// uses-cert: stamp GOLD 0B5B-94D4-7C79-103D
struct WriteOutputRouting {
    /// The strip.
    MixerOutput output;
    /// Its cross gains.
    StereoCross cross;

    /// Same step.
    [[nodiscard]] bool operator==(const WriteOutputRouting&) const = default;
};

/// Power an output on or off.
// uses-cert: stamp GOLD D881-7998-D6B4-A363
struct SwitchOutputPower {
    /// The strip.
    MixerOutput output;
    /// Its power.
    OutputPower power;

    /// Same step.
    [[nodiscard]] bool operator==(const SwitchOutputPower&) const = default;
};

/// One thing to do on the program.
using SceneStep = std::variant<WriteHeadroom, WriteInputLevel, WriteInputMute,
    WriteOutputLevel, WriteOutputMute, WriteOutputRouting, SwitchOutputPower>;

}  // namespace dsp::mixer::scene
