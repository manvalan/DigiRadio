// uses-cert: stamp-file GOLD 86C1-06E1-7F9B-9D9E
/// @file
/// Division that rounds down, for instants before 1970.
#pragma once

#include <cstdint>

namespace svc {

/// Quotient rounded down; the divisor is positive.
// uses-cert: stamp GOLD 2E46-E05A-02AF-951B
[[nodiscard]] constexpr std::int64_t floorDiv(std::int64_t value,
                                              std::int64_t divisor)
{
    return value / divisor - (value % divisor < 0 ? 1 : 0);
}

/// Remainder from 0 to divisor - 1; the divisor is positive.
// uses-cert: stamp GOLD E0F9-5C97-7FE1-2844
[[nodiscard]] constexpr std::int64_t floorMod(std::int64_t value,
                                              std::int64_t divisor)
{
    return value - floorDiv(value, divisor) * divisor;
}

}  // namespace svc
