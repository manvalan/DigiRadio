// uses-cert: stamp-file GOLD B3C1-BA4D-66C9-40B7
/// @file
/// Where a firmware image of the chip comes from.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/radio_error.hpp"

namespace radio {

/// One firmware image, read in pieces so that it never has to be in RAM.
// uses-cert: stamp GOLD 482F-78C0-31C0-616B
class IImageSource {
public:
    virtual ~IImageSource() = default;

    /// Bytes of the image; 0 when there is none.
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;

    /// Copies bytes from an offset of the image. Fills out, or stops at the
    /// end of the image, and returns how many bytes it copied: fewer than
    /// that means the image could not be read.
    [[nodiscard]] virtual RadioResult<std::size_t> read(
        std::size_t offset, std::span<std::uint8_t> out) const = 0;

    /// CRC-32 the whole image must have.
    [[nodiscard]] virtual std::uint32_t expectedCrc() const noexcept = 0;
};

}  // namespace radio
