// uses-cert: stamp-file GOLD B56C-7A15-077B-D2CE
/// @file
/// Check of an image against its CRC-32.

#include "radio/image_verifier.hpp"

#include "radio/image_crc32.hpp"

namespace radio {

namespace {

/// CRC-32 of the whole image.
// uses-cert: stamp GOLD BD42-08EF-E785-5FD1
RadioResult<std::uint32_t> checksum(const IImageSource& source,
                                    std::span<std::uint8_t> scratch)
{
    Crc32 crc;
    for (std::size_t at = 0; at < source.size();) {
        const auto got = source.read(at, scratch);
        if (!got) {
            return std::unexpected(got.error());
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
