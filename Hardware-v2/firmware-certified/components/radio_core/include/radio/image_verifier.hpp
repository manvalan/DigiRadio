// uses-cert: stamp-file GOLD E194-B1B5-AA6A-8B44
/// @file
/// Check of a firmware image against its CRC-32, before it goes to the chip.
#pragma once

#include <cstdint>
#include <span>

#include "radio/image_source.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Reads an image in pieces and compares its CRC-32.
// uses-cert: stamp GOLD DB62-856D-7276-DC29
class ImageVerifier {
public:
    /// Ok when the image has the expected CRC; ImageCorrupt when it does
    /// not. ImageMissing for an image of size 0, Bus when it cannot be read
    /// to its end, BadArgument for an empty scratch buffer. The pieces are
    /// read into scratch, so its size is the only RAM the check needs.
    [[nodiscard]] static RadioStatus verify(
        const IImageSource& source, std::span<std::uint8_t> scratch);
};

}  // namespace radio
