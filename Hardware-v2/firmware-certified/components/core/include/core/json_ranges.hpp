// uses-cert: stamp-file GOLD 3EC4-3CDD-357E-1F8B
/// @file
/// Ranges of the limits of the JSON recogniser.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/json_constants.hpp"

namespace core::json {

/// How many containers may be open at once.
// uses-cert: stamp GOLD 5452-BA01-3DDF-5D30
struct NestingDepthRange {
    /// Only values that hold no other value.
    static constexpr std::uint8_t kMin{0};
    /// Deepest the recogniser accepts.
    static constexpr std::uint8_t kMax{kDeepestNesting};
};

/// How many members or elements one container may hold.
// uses-cert: stamp GOLD C72A-5B2B-66AB-6CA6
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
