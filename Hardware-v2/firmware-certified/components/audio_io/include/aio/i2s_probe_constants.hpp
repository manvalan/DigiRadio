// uses-cert: stamp-file GOLD 2D93-37F1-0B17-0089
/// @file
/// Limits of the values of the I2S probe. Values only.
#pragma once

#include "core/quantity.hpp"

namespace aio {

/// Frequencies of a probe tone; the probe itself asks multiples of 100 Hz.
// uses-cert: stamp GOLD 4B66-DDD3-A18D-4D89
struct ProbeFrequencyRange {
    /// Lowest.
    static constexpr core::Frequency<core::Hz> kMin{100};
    /// Highest.
    static constexpr core::Frequency<core::Hz> kMax{20000};
};

/// Peak levels of a probe tone.
// uses-cert: stamp GOLD 6D70-7853-8F24-45AF
struct ProbeLevelRange {
    /// Faintest.
    static constexpr core::Level<core::ddBFS> kMin{-1200};
    /// Full scale.
    static constexpr core::Level<core::ddBFS> kMax{0};
};

/// Time a tone is sent.
// uses-cert: stamp GOLD 2B6A-DC70-EA5B-DA7B
struct ProbeDurationRange {
    /// Shortest.
    static constexpr core::Delay<core::ms> kMin{10};
    /// Longest.
    static constexpr core::Delay<core::ms> kMax{1000};
};

}  // namespace aio
