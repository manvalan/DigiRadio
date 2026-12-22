// uses-cert: stamp-file GOLD 87ED-B958-9912-FD45
/// @file
/// Limits of the sound routes. Values only: no function lives here.
#pragma once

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

}  // namespace api
