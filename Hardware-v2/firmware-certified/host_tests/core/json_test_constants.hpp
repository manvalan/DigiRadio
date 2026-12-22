// uses-cert: stamp-file GOLD F842-834B-52EE-31B5
/// @file
/// Limits used by the tests of the JSON recogniser.
#pragma once

#include <cstddef>
#include <cstdint>

namespace core_test {

/// Longest text of the ordinary tests.
constexpr std::int64_t kRoomyBytes = 4096;

/// Nesting of the ordinary tests.
constexpr std::uint8_t kTestDepth = 3;

/// Members of the ordinary tests.
constexpr std::uint16_t kTestMembers = 3;

}  // namespace core_test
