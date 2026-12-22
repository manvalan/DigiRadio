// uses-cert: stamp-file GOLD 83BF-456F-9FAD-874F
/// @file
/// The word a table has for a value of an enum.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace compose {

/// The entry at the position of the value.
template <typename Enum, std::size_t N>
// uses-cert: stamp GOLD 98B9-E4CD-B00B-E82E
[[nodiscard]] constexpr std::string_view wordOf(
    const std::array<std::string_view, N>& words, Enum value) noexcept
{
    return words[static_cast<std::size_t>(value)];
}

}  // namespace compose
