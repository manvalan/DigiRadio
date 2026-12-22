// uses-cert: stamp-file GOLD 87A0-1DFD-1462-F463
/// @file
/// Limits of the sound routes. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api {

/// Levels of the stereo and bass enhancement.
// uses-cert: stamp GOLD D1CA-9D2A-B77B-ED94
struct EnhanceLevelRange {
    /// No effect.
    static constexpr std::uint8_t kMin = 0;
    /// Full effect.
    static constexpr std::uint8_t kMax = 100;
};

/// Bands of the spectrum analyser of the DSP.
constexpr std::size_t kVuBandCount = 5;

}  // namespace api
