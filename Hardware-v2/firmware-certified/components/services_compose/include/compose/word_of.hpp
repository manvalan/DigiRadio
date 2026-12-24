// uses-cert: stamp-file GOLD 91FA-8596-E893-2AB8
/// @file
/// The word a table has for a value of an enum.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace compose {

/// The entry at the position of the value.
template <typename Enum, std::size_t N>
// uses-cert: stamp GOLD EE0D-9B98-2CCC-75CC
[[nodiscard]] constexpr std::string_view wordOf(
    const std::array<std::string_view, N>& words, Enum value) noexcept
{
    return words[static_cast<std::size_t>(value)];
}

}  // namespace compose
