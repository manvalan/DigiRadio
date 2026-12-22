// uses-cert: stamp-file GOLD A51C-8FF4-B8DB-B161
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

/// Longest name of a parameter cell, in bytes.
constexpr std::size_t kMaxDspParamNameBytes = 32;

/// First printable ASCII character.
constexpr char kFirstPrintable = ' ';

/// Last printable ASCII character.
constexpr char kLastPrintable = '~';

/// Values of a cell in the 8.24 fixed point format.
// uses-cert: stamp GOLD 03C8-31D7-FCE6-BF92
struct DspParamRange {
    /// Smallest value.
    static constexpr double kMin = -128;
    /// Largest value.
    static constexpr double kMax = 128;
};

}  // namespace api
