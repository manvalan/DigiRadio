// uses-cert: stamp-file GOLD FE87-D18A-5501-7EFD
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

/// Why a change of the mixer, or a state of it, is refused. AnalogOff and
/// Busy come from whoever carries the change out.
enum class MixerRefusal : std::uint8_t {
    FixedLevel,
    NoMute,
    OutOfRange,
    AnalogOff,
    Busy,
};

/// The levels a strip may be at, both ends included.
// uses-cert: stamp GOLD 73E3-4440-35B5-3242
struct LevelSpan {
    /// Lowest level.
    core::Level<core::ddB> lowest;
    /// Highest level.
    core::Level<core::ddB> highest;
};

/// What the loaded program lets one strip do.
// uses-cert: stamp GOLD 6E05-15E0-D29B-FCB6
struct StripCapability {
    /// Whether the level moves.
    LevelKind level;
    /// How it is muted.
    MuteKind mute;
    /// Where the level may be.
    LevelSpan span;
};

/// What the loaded program lets the mixer do.
// uses-cert: stamp GOLD 5684-F105-A35B-1125
struct MixerCapabilities {
    /// One per input, in the order of MixerInput.
    std::array<StripCapability, kMixerStripCount> inputs;
    /// One per output, in the order of MixerOutput.
    std::array<StripCapability, kMixerStripCount> outputs;
    /// Whether inputs can be summed.
    SumKind sum;
};

}  // namespace dsp
