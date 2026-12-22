// uses-cert: stamp-file GOLD 12F3-46F5-88EF-1ABA
/// @file
/// Limits of the alternate frequency following.
#pragma once

#include <cstdint>

namespace api {

/// Longest interval between two tries to return to DAB, in minutes; zero
/// never tries.
constexpr std::int64_t kMaxDabReturnMinutes = 120;

}  // namespace api
