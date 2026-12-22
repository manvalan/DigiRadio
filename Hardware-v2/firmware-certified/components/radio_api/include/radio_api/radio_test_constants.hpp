// uses-cert: stamp-file GOLD 5EA4-9E96-3F77-1649
/// @file
/// Limits of the test tone of the tuner. Values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace radio_api {

/// Frequencies of the wake tone of the Si4684.
// uses-cert: stamp GOLD 14BE-8444-79D5-7A6E
struct ToneFrequencyRange {
    /// Lowest.
    static constexpr core::Frequency<core::Hz> kMin{100};
    /// Highest.
    static constexpr core::Frequency<core::Hz> kMax{2000};
};

/// Amplitude steps of the wake tone.
// uses-cert: stamp GOLD AB6B-7D2B-0010-285D
struct ToneAmplitudeRange {
    /// Quietest.
    static constexpr std::uint8_t kMin = 0;
    /// Loudest.
    static constexpr std::uint8_t kMax = 31;
};

}  // namespace radio_api
