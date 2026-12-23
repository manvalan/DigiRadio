// uses-cert: stamp-file GOLD 79E2-9940-91D1-D9E7
/// @file
/// Limits of the sound routes. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api {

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
