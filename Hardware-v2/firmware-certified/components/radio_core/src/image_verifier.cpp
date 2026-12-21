// uses-cert: stamp-file GOLD 7083-D477-B312-E582
/// @file
/// Check of an image against its CRC-32.

#include "radio/image_verifier.hpp"

#include <algorithm>

#include "radio/image_crc32.hpp"

namespace radio {

namespace {

/// CRC-32 of the whole image.
// uses-cert: stamp GOLD 2C18-50BD-B1B4-DA6C
RadioResult<std::uint32_t> checksum(const IImageSource& source,
                                    std::span<std::uint8_t> scratch)
{
    Crc32 crc;
    for (std::size_t at = 0; at < source.size();) {
        const auto got = source.read(at, scratch);
        if (!got) {
            return std::unexpected(got.error());
        }
        if (*got != std::min(scratch.size(), source.size() - at)) {
            return std::unexpected(RadioError::Bus);
        }
        crc.update(scratch.first(*got));
        at += *got;
    }
    return crc.value();
}

}  // namespace

// uses-cert: stamp GOLD 0ADB-D58D-1A52-1D4F
RadioStatus ImageVerifier::verify(const IImageSource& source,
                                  std::span<std::uint8_t> scratch)
{
    if (source.size() == 0) {
        return std::unexpected(RadioError::ImageMissing);
    }
    const auto found = checksum(source, scratch);
    if (!found) {
        return std::unexpected(found.error());
    }
    if (*found != source.expectedCrc()) {
        return std::unexpected(RadioError::ImageCorrupt);
    }
    return {};
}

}  // namespace radio
