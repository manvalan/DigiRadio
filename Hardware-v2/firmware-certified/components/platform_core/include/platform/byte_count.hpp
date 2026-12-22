// uses-cert: stamp-file GOLD E830-AB02-C977-0996
/// @file
/// The length of a byte buffer as an amount of memory.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace platform {

/// The number of bytes a buffer holds or a transfer moved.
// uses-cert: stamp GOLD 8343-F560-0EE7-2F90
[[nodiscard]] constexpr core::Size<core::bytes> byteCount(
    std::size_t count) noexcept
{
    return core::Size<core::bytes>(static_cast<core::bytes::Rep>(count));
}

}  // namespace platform
