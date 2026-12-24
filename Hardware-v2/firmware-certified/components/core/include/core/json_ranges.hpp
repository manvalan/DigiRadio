// uses-cert: stamp-file GOLD CA58-7877-4112-78B7
/// @file
/// Ranges of the limits of the JSON recogniser.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/json_constants.hpp"

namespace core::json {

/// How many containers may be open at once.
// uses-cert: stamp GOLD D8C8-B409-0E0C-26B0
struct NestingDepthRange {
    /// Only values that hold no other value.
    static constexpr std::uint8_t kMin{0};
    /// Deepest the recogniser accepts.
    static constexpr std::uint8_t kMax{kDeepestNesting};
};

/// How many members or elements one container may hold.
// uses-cert: stamp GOLD 407C-90D7-87E6-A895
struct MemberCountRange {
    /// Only empty containers.
    static constexpr std::uint16_t kMin{0};
    /// Most the recogniser accepts.
    static constexpr std::uint16_t kMax{kMostMembers};
};

/// Limit of the nesting.
using NestingDepth = Bounded<std::uint8_t, NestingDepthRange>;

/// Limit of the members of an object and of the elements of an array.
using MemberCount = Bounded<std::uint16_t, MemberCountRange>;

}  // namespace core::json
