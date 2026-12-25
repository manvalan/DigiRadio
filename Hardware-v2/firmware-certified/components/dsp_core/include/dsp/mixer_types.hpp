// uses-cert: stamp-file GOLD 4202-EF89-8C00-4A80
/// @file
/// The strips of the mixer and what a program lets each of them do.
#pragma once

#include <array>
#include <cstdint>

#include "core/quantity.hpp"
#include "dsp/mixer_constants.hpp"

namespace dsp {

/// Inputs of the mixer, in the order of their strips.
enum class MixerInput : std::uint8_t { Radio, Bluetooth, Esp32 };

/// Outputs of the mixer, in the order of their strips.
enum class MixerOutput : std::uint8_t { BtSpeaker, Toslink, Esp32 };

/// Whether the level of a strip can be moved.
enum class LevelKind : std::uint8_t { Variable, Fixed };

/// How a strip is muted: by a ramp of the program, only remembered until it
/// can act, or not at all.
enum class MuteKind : std::uint8_t { Ramped, Stored, Unavailable };

/// Whether the inputs are heard one at a time or summed.
enum class SumKind : std::uint8_t { OneAtATime, Sum };

/// Why a change of the mixer, or a state of it, is refused. AnalogOff, Busy
/// and the held sound come from whoever carries the change out; the Held
/// values are last, in the order of HoldReason.
enum class MixerRefusal : std::uint8_t {
    FixedLevel,
    NoMute,
    OutOfRange,
    AnalogOff,
    Busy,
    HeldStopping,
    HeldSleepFade,
    HeldDspDownload,
    HeldOta,
    HeldRestart,
    HeldStandby,
};

/// The levels a strip may be at, both ends included.
// uses-cert: stamp GOLD 6E74-3962-2FB9-4986
struct LevelSpan {
    /// Lowest level.
    core::Level<core::ddB> lowest;
    /// Highest level.
    core::Level<core::ddB> highest;
};

/// What the loaded program lets one strip do.
// uses-cert: stamp GOLD 0C88-11DE-8E81-96F8
struct StripCapability {
    /// Whether the level moves.
    LevelKind level;
    /// How it is muted.
    MuteKind mute;
    /// Where the level may be.
    LevelSpan span;
};

/// What the loaded program lets the mixer do.
// uses-cert: stamp GOLD 551F-8969-0119-96A5
struct MixerCapabilities {
    /// One per input, in the order of MixerInput.
    std::array<StripCapability, kMixerStripCount> inputs;
    /// One per output, in the order of MixerOutput.
    std::array<StripCapability, kMixerStripCount> outputs;
    /// Whether inputs can be summed.
    SumKind sum;
};

}  // namespace dsp
