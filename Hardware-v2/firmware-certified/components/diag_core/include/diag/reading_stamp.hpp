// uses-cert: stamp-file GOLD 143F-F4C8-7385-29AB
/// @file
/// The instant of the clock as a reading keeps it.
#pragma once

#include <cstdint>

#include "core/monotonic_clock.hpp"

namespace diag {

/// The 32 bits of a Reading instant, as the registry reads its clock; they
/// wrap with them and the ages stay right across the wrap.
// uses-cert: stamp GOLD 23B0-B5D4-95B4-811C
[[nodiscard]] constexpr std::uint32_t stampOf(
    core::Instant<core::ms> at) noexcept
{
    return static_cast<std::uint32_t>(at.fromOrigin().value());
}

}  // namespace diag
