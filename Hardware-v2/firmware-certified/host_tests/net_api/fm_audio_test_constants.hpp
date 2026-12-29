// uses-cert: stamp-file GOLD 4845-FC3D-2602-5A8D
/// @file
/// Values of the FM audio in the tests of /api/tuner/signal.
#pragma once

#include <cstdint>

namespace api_test {

/// Separation, cut-off (12.5 kHz) and soft mute of a stereo station.
constexpr std::int32_t kSeparationPct = 37;
constexpr std::int32_t kHighCutHz = 12500;
constexpr std::int32_t kSoftMuteDb = 8;

/// The lowest cut-off the chip reports: 1 kHz.
constexpr std::int32_t kLowestHighCutHz = 1000;

}  // namespace api_test
