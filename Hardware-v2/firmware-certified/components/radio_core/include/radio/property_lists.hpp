// uses-cert: stamp-file GOLD 2B5F-562E-525E-F3CC
/// @file
/// Lists of properties put one after the other, at compile time, so that
/// each factory gives its own list and the post-boot plan joins them.
#pragma once

#include <array>
#include <cstddef>
#include <utility>

#include "radio/property.hpp"

namespace radio {

namespace detail {

/// The properties of first followed by those of second, one per index.
template <std::size_t A, std::size_t B, std::size_t... I>
// uses-cert: stamp GOLD E88A-3449-A5DD-D7DA
constexpr std::array<Property, A + B> joinedAt(
    const std::array<Property, A>& first,
    const std::array<Property, B>& second,
    std::index_sequence<I...>) noexcept
{
    return {(I < A ? first[I] : second[I - A])...};
}

}  // namespace detail

/// The properties of first followed by those of second.
template <std::size_t A, std::size_t B>
// uses-cert: stamp GOLD 75A2-94CF-4669-E4B5
[[nodiscard]] constexpr std::array<Property, A + B> joined(
    const std::array<Property, A>& first,
    const std::array<Property, B>& second) noexcept
{
    return detail::joinedAt(first, second,
                            std::make_index_sequence<A + B>{});
}

}  // namespace radio
