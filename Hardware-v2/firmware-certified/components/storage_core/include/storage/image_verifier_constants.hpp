// uses-cert: stamp-file GOLD 477E-F73E-A3CB-30E7
/// @file
/// Sizes used to verify a stored image.
#pragma once

#include <cstddef>

namespace storage {

/// Bytes that one read of the verification asks for.
inline constexpr std::size_t kVerifyChunkBytes = 256;

}  // namespace storage
