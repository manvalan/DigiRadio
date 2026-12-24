// uses-cert: stamp-file GOLD 8025-5A51-EAC4-C8CB
/// @file
/// The values of the strips of the v6 mixer. They live in dsp::mixer, apart
/// from the strips of program v5.1.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "dsp/mix_scene_constants.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp::mixer {

/// Gain of a strip, from closed to the highest boost.
using ChannelGain = core::Bounded<core::Level<core::ddB>, ChannelGainRange>;

/// Room kept ahead of the sum of the inputs.
using Headroom = core::Bounded<core::Level<core::ddB>, HeadroomRange>;

/// The gain at which nothing passes.
constexpr ChannelGain kClosedChannel = ChannelGain::fixed(kClosedLevel);

/// The gain that leaves the level as it is.
constexpr ChannelGain kUnityChannel = ChannelGain::fixed(kUnityLevel);

/// Whether nothing passes at that gain.
// uses-cert: stamp GOLD E7BE-84F7-C740-CDE2
[[nodiscard]] constexpr bool isClosed(ChannelGain gain) noexcept
{
    return gain == kClosedChannel;
}

/// Which input channel each output channel plays.
enum class StereoRouting : std::uint8_t {
    Stereo,
    Mono,
    Swapped,
    LeftOnly,
    RightOnly,
};

/// Whether an output is powered.
enum class OutputPower : std::uint8_t { Off, On };

/// One input of a scene.
// uses-cert: stamp GOLD 39EC-CBC7-AF45-3855
struct InputStrip {
    /// Its gain.
    ChannelGain level;
    /// Its mute.
    MuteState mute;

    /// Same strip.
    [[nodiscard]] bool operator==(const InputStrip&) const = default;
};

/// One output of a scene.
// uses-cert: stamp GOLD 688B-68ED-CE39-015F
struct OutputStrip {
    /// Its gain.
    ChannelGain level;
    /// Its mute.
    MuteState mute;
    /// Its routing.
    StereoRouting routing;
    /// Its power.
    OutputPower power;

    /// Same strip.
    [[nodiscard]] bool operator==(const OutputStrip&) const = default;
};

}  // namespace dsp::mixer
