// uses-cert: stamp-file GOLD 79F7-815E-13C4-986D
/// @file
/// A count of bytes held by the standard library as an amount of memory.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace boot {

/// The amount of memory of a count of bytes, such as the length of a block.
// uses-cert: stamp GOLD 6E83-B52B-693E-B92A
[[nodiscard]] constexpr core::Size<core::bytes> byteSize(
    std::size_t count) noexcept
{
    return core::Size<core::bytes>(static_cast<core::bytes::Rep>(count));
}

}  // namespace boot
