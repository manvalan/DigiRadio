// uses-cert: stamp-file GOLD A4F2-B3AF-87AA-D630
/// @file
/// The unit of the PCM that goes to the DSP.
#pragma once

#include <cstdint>

namespace stream {

/// One instant of stereo PCM of 16 bits.
// uses-cert: stamp GOLD 16F4-7AD8-2B48-6059
struct StereoFrame {
    /// Left channel.
    std::int16_t left = 0;
    /// Right channel.
    std::int16_t right = 0;

    /// Same two samples.
    [[nodiscard]] bool operator==(const StereoFrame&) const = default;
};

}  // namespace stream
