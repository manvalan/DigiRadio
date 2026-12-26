// uses-cert: stamp-file GOLD 27BD-FD41-C72C-E70B
/// @file
/// The words and bytes of the power member of the health card, shared by
/// its parts.
#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "power/bq25896_registers.hpp"

namespace power {

/// Words of VbusPresence, in its order.
inline constexpr auto kSourceWords =
    std::to_array<std::string_view>({"none", "usb"});

/// The word of a value, from the table in the order of its type.
template <typename Value, std::size_t Size>
// uses-cert: stamp GOLD 904C-3EA3-20CD-89CA
[[nodiscard]] std::string_view wordOf(
    const std::array<std::string_view, Size>& words, Value value) noexcept
{
    return words[static_cast<std::size_t>(value)];
}

/// The byte as "0x" and two digits.
[[nodiscard]] std::string hexOf(ChargerByte byte);

}  // namespace power
