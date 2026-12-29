// uses-cert: stamp-file GOLD 2FDF-2ACA-2891-0F26
/// @file
/// Limits of the alternate frequency following.
#pragma once

#include <cstdint>

namespace api {

/// Longest interval between two tries to return to DAB, in minutes; zero
/// never tries.
constexpr std::int64_t kMaxDabReturnMinutes = 120;

/// Hertz in a kilohertz, to write the high cut in kHz.
constexpr double kHertzPerKilohertz = 1000.0;

}  // namespace api
