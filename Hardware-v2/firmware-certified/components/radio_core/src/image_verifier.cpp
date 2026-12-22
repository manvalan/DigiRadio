// uses-cert: stamp-file GOLD 9C83-005E-D0F1-7875
/// @file
/// Check of an image against its CRC-32.

#include "radio/image_verifier.hpp"

#include <algorithm>

#include "radio/image_crc32.hpp"

namespace radio {

namespace {

/// CRC-32 of the whole image.
// uses-cert: stamp GOLD 6206-9022-6AAC-5E14
RadioResult<core::Crc32> checksum(const IImageSource& source,
                                    std::span<std::uint8_t> scratch)
{
    Crc32Accumulator crc;
    const auto total = static_cast<std::size_t>(source.size().value());
    for (std::size_t at = 0; at < total;) {
        const auto got = source.read(ImageOffset{core::Size<core::bytes>(at)},
                                     scratch);
        if (!got) {
            return std::unexpected(got.error());
        }
        if (*got != std::min(scratch.size(), total - at)) {
            return std::unexpected(RadioError::Bus);
        }
        crc.update(scratch.first(*got));
        at += *got;
    }
    return crc.value();
}

}  // namespace

// uses-cert: stamp GOLD D2BB-6EE3-4190-B972
RadioStatus ImageVerifier::verify(const IImageSource& source,
                                  std::span<std::uint8_t> scratch)
{
    if (scratch.empty()) {
        return std::unexpected(RadioError::BadArgument);
    }
    if (source.size() == core::Size<core::bytes>{0}) {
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
