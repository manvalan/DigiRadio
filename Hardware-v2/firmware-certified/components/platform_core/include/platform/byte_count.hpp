// uses-cert: stamp-file GOLD D575-1633-9BC4-163E
/// @file
/// The length of a byte buffer as an amount of memory.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace platform {

/// The number of bytes a buffer holds or a transfer moved.
// uses-cert: stamp GOLD BD9A-7692-3A90-DFE4
[[nodiscard]] constexpr core::Size<core::bytes> byteCount(
    std::size_t count) noexcept
{
    return core::Size<core::bytes>(static_cast<core::bytes::Rep>(count));
}

}  // namespace platform
