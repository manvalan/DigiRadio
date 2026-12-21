// uses-cert: stamp-file GOLD 95EF-6F46-AFB6-69A2
/// @file
/// Values used only by the net_api host tests.
#pragma once

#include <cstddef>

namespace api_test {

/// Levels of nesting that are still accepted, the outer object included.
constexpr std::size_t kDeepestAccepted = 4;

/// Members of one object that are still accepted.
constexpr std::size_t kMostMembers = 32;

/// Bytes of the largest body that is still accepted.
constexpr std::size_t kLargestBody = 2048;

}  // namespace api_test
