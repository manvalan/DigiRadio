// uses-cert: stamp-file GOLD 554C-CC82-E857-6316
/// @file
/// Where a firmware image of the chip comes from.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/ids.hpp"
#include "radio/radio_error.hpp"
#include "radio/store_types.hpp"

namespace radio {

/// One firmware image, read in pieces so that it never has to be in RAM.
// uses-cert: stamp GOLD E82F-F56E-FD05-380F
class IImageSource {
public:
    virtual ~IImageSource() = default;

    /// Bytes of the image; 0 when there is none.
    [[nodiscard]] virtual core::Size<core::bytes> size() const noexcept = 0;

    /// Copies bytes from an offset of the image. Fills out, or stops at the
    /// end of the image, and returns how many bytes it copied: fewer than
    /// that means the image could not be read.
    [[nodiscard]] virtual RadioResult<std::size_t> read(
        ImageOffset offset, std::span<std::uint8_t> out) const = 0;

    /// CRC-32 the whole image must have.
    [[nodiscard]] virtual core::Crc32 expectedCrc() const noexcept = 0;
};

}  // namespace radio
