// uses-cert: stamp-file GOLD AB2E-0205-8680-8039
/// @file
/// The length of a text as an amount of memory.
#pragma once

#include <string_view>

#include "core/quantity.hpp"

namespace core {

/// Bytes of the text, without any terminator.
// uses-cert: stamp GOLD EDB0-BEE3-5864-F75E
[[nodiscard]] constexpr Size<bytes> sizeOf(std::string_view text) noexcept
{
    return Size<bytes>(static_cast<bytes::Rep>(text.size()));
}

}  // namespace core
