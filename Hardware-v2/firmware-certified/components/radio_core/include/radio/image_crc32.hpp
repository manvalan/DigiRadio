// uses-cert: stamp-file GOLD AB2A-8610-FAD3-95C2
/// @file
/// CRC-32 of an image, computed piece by piece. It is the check value of the
/// legacy BlobStore (zlib CRC-32).
#pragma once

#include <cstdint>
#include <span>

#include "core/ids.hpp"
#include "radio/image_store_constants.hpp"

namespace radio {

/// Running CRC-32 of the bytes fed so far.
// uses-cert: stamp GOLD 84E0-03E2-18DC-A7D0
class Crc32Accumulator {
public:
    /// Adds the next piece of the data.
    void update(std::span<const std::uint8_t> bytes) noexcept;

    /// CRC-32 of everything fed so far.
    [[nodiscard]] core::Crc32 value() const noexcept;

private:
    std::uint32_t register_ = kImageCrcInitial;
};

}  // namespace radio
