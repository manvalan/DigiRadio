// uses-cert: stamp-file GOLD F6D0-05DA-FFDA-6111
/// @file
/// The longest word of a table of names, for the worst cases of the health
/// sections.
#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <span>
#include <string_view>

namespace boot_test {

/// Where the longest of the words is: its value, for an enum named in that
/// order.
// uses-cert: stamp GOLD A791-4EDB-4D22-C9E0
inline std::size_t longestAt(std::span<const std::string_view> words)
{
    const auto found =
        std::ranges::max_element(words, {}, &std::string_view::size);
    return static_cast<std::size_t>(std::distance(words.begin(), found));
}

/// The value of the enum whose name is the longest of the words.
template <typename Enum>
// uses-cert: stamp GOLD FBAB-CE5B-90BE-30CA
Enum longestOf(std::span<const std::string_view> words)
{
    return static_cast<Enum>(longestAt(words));
}

/// The longest of the words.
// uses-cert: stamp GOLD B542-25D1-F151-5BC8
inline std::string_view longestWord(std::span<const std::string_view> words)
{
    return words[longestAt(words)];
}

}  // namespace boot_test
