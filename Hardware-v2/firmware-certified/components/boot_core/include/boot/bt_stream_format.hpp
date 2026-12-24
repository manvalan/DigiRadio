// uses-cert: stamp-file GOLD 69F4-AE14-35F1-7FD1
/// @file
/// The format of the audio stream the BT1058 told, as plain values shared
/// between the module that reads it and the health card that shows it.
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"

namespace boot {

/// A sample rate of the audio.
using SampleRate = core::Frequency<core::Hz>;

/// The codec of the A2DP link, numbered as +A2DPENC does.
enum class A2dpCodec : std::uint8_t {
    /// SBC.
    Sbc = 1,
    /// AAC.
    Aac,
};

/// The last valid value of each member the module told; empty what it never
/// told with a value this firmware knows.
// uses-cert: stamp GOLD E905-174C-C0A1-F904
struct BtStreamFormat {
    /// Rate of the I2S input of the module, from +I2SSR.
    std::optional<SampleRate> i2s;
    /// Rate of the A2DP link, from +A2DPSR.
    std::optional<SampleRate> a2dp;
    /// Codec of the A2DP link, from +A2DPENC.
    std::optional<A2dpCodec> codec;
};

/// Whether the module said it streamed while the DSP gave no audio clock.
enum class BtEarlyStream : std::uint8_t {
    /// It did not.
    Unseen,
    /// +A2DPSTAT=5 arrived before the clock of the DSP.
    Seen,
};

/// All that is known of the stream since the module was powered.
// uses-cert: stamp GOLD 1A57-6747-BC60-43DC
struct BtStreamReport {
    /// The format told.
    BtStreamFormat format;
    /// Whether it streamed without the clock of the DSP.
    BtEarlyStream early = BtEarlyStream::Unseen;
    /// Lines of the format dropped because their value is not valid; it
    /// stops at its maximum.
    std::uint16_t discarded = 0;
};

}  // namespace boot
