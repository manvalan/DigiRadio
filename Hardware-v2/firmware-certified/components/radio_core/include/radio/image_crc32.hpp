// uses-cert: stamp-file GOLD EBDA-598B-9FD8-A2D8
/// @file
/// CRC-32 of an image, computed piece by piece. It is the check value of the
/// legacy BlobStore (zlib CRC-32).
#pragma once

#include <cstdint>
#include <span>

#include "radio/image_store_constants.hpp"

namespace radio {

/// Running CRC-32 of the bytes fed so far.
// uses-cert: stamp GOLD E30D-8853-9817-0FEB
class Crc32 {
public:
    /// Adds the next piece of the data.
    void update(std::span<const std::uint8_t> bytes) noexcept;

    /// CRC-32 of everything fed so far.
    [[nodiscard]] std::uint32_t value() const noexcept;

private:
    std::uint32_t register_ = kImageCrcInitial;
};

}  // namespace radio
