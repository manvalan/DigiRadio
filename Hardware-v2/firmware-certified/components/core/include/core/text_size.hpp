// uses-cert: stamp-file GOLD 04C0-15AE-9D58-96E6
/// @file
/// The length of a text as an amount of memory.
#pragma once

#include <string_view>

#include "core/quantity.hpp"

namespace core {

/// Bytes of the text, without any terminator.
// uses-cert: stamp GOLD E914-CEE4-CAE3-8798
[[nodiscard]] constexpr Size<bytes> sizeOf(std::string_view text) noexcept
{
    return Size<bytes>(static_cast<bytes::Rep>(text.size()));
}

}  // namespace core
