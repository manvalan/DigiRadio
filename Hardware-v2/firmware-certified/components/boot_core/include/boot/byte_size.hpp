// uses-cert: stamp-file GOLD B754-F8B7-F92A-D509
/// @file
/// A count of bytes held by the standard library as an amount of memory.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace boot {

/// The amount of memory of a count of bytes, such as the length of a block.
// uses-cert: stamp GOLD DAF9-F2E9-CE66-92F2
[[nodiscard]] constexpr core::Size<core::bytes> byteSize(
    std::size_t count) noexcept
{
    return core::Size<core::bytes>(static_cast<core::bytes::Rep>(count));
}

}  // namespace boot
