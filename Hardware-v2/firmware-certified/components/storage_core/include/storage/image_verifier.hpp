// uses-cert: stamp-file GOLD 1ACE-31D2-1265-2FEF
/// @file
/// Proof that a stored image is the expected one, by reading all of it.
/// Nothing is assumed: what cannot be read does not pass.
#pragma once

#include <cstdint>

#include "storage/block_reader.hpp"
#include "storage/image_verifier_constants.hpp"

namespace storage {

/// What the stored image must be.
// uses-cert: stamp GOLD 700E-A294-761B-8875
struct ImageExpectation {
    /// Length of the image in bytes, from offset 0.
    std::uint32_t size;
    /// CRC-32/IEEE of those bytes.
    std::uint32_t crc32;
};

/// Result of a verification.
enum class ImageVerdict : std::uint8_t {
    /// Every byte was read and the CRC is the expected one.
    Match,
    /// Every byte was read and the CRC differs.
    Mismatch,
    /// A read failed or returned fewer or more bytes than asked.
    ReadError,
};

/// Reads the image in chunks of kVerifyChunkBytes and compares its CRC.
[[nodiscard]] ImageVerdict verifyImage(IBlockReader& reader,
                                       const ImageExpectation& expected);

}  // namespace storage
