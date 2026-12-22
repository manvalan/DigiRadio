// uses-cert: stamp-file GOLD 7E69-5AA2-3709-7C53
/// @file
/// The clock of the loop in the unit the services still take.
#pragma once

#include <cstdint>

#include "core/point.hpp"

namespace compose {

/// Milliseconds since boot, wrapping at 2^32 as the services expect. Who
/// records a choice of the listener must use this same reading.
// uses-cert: stamp GOLD 1A07-2E03-82D9-D051
[[nodiscard]] constexpr std::uint32_t wrappedMillis(
    core::Instant<core::ms> now) noexcept
{
    return static_cast<std::uint32_t>(now.fromOrigin().value());
}

}  // namespace compose
