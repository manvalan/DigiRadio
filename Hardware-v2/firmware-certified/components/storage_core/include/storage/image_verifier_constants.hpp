// uses-cert: stamp-file GOLD F950-E8E2-6806-861D
/// @file
/// Sizes used to verify a stored image.
#pragma once

#include <cstddef>

namespace storage {

/// Bytes that one read of the verification asks for.
inline constexpr std::size_t kVerifyChunkBytes = 256;

}  // namespace storage
