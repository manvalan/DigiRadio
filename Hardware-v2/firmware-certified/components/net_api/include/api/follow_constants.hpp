// uses-cert: stamp-file GOLD 8B59-BD24-D011-0FAB
/// @file
/// Limits of the alternate frequency following.
#pragma once

#include <cstdint>

namespace api {

/// Longest interval between two tries to return to DAB, in minutes; zero
/// never tries.
constexpr std::int64_t kMaxDabReturnMinutes = 120;

}  // namespace api
