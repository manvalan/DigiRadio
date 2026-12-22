// uses-cert: stamp-file GOLD 33B9-25A3-689B-83F2
/// @file
/// Checks of the self boot image.

#include "dsp/selfboot_image.hpp"

#include <cstddef>

#include "dsp/big_endian.hpp"
#include "dsp/dsp_constants.hpp"

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;

/// Where the footer starts: after the header and the block marked last.
// uses-cert: stamp GOLD CEB8-0486-835B-5E96
std::expected<std::size_t, U14Error> footerAt(Bytes image)
{
    std::size_t at = kSelfBootHeaderBytes;
    while (at + kSelfBootBlockBytes <= image.size()) {
        const auto block = image.subspan(at, kSelfBootBlockBytes);
        const std::size_t words = readBigEndian(
            block.subspan(kSelfBootLengthOffset, kSelfBootLengthBytes));
        at += kSelfBootBlockBytes + words * kSelfBootWordBytes;
        if ((block[0] & kSelfBootLastBlock) != 0) {
            return at;
        }
    }
    return std::unexpected(U14Error::BadImage);
}

/// True when the footer holds the sum of all the words before it.
// uses-cert: stamp GOLD 69B4-6F13-301E-4A6C
bool sumMatches(Bytes image, std::size_t footer)
{
    std::uint64_t sum = 0;
    for (std::size_t at = 0; at < footer; at += kSelfBootWordBytes) {
        sum += readBigEndian(image.subspan(at, kSelfBootWordBytes));
    }
    const auto held = image.subspan(footer, kSelfBootFooterBytes);
    const std::uint64_t high = readBigEndian(held.first(kSelfBootWordBytes));
    const std::uint64_t low = readBigEndian(held.last(kSelfBootWordBytes));
    return sum == ((high << (kSelfBootWordBytes * kByteBits)) | low);
}

}  // namespace

// uses-cert: stamp GOLD FBBF-A573-E918-02AF
std::expected<SelfBootImage, U14Error> SelfBootImage::parse(Bytes bytes)
{
    if (bytes.size() != kSelfBootImageBytes
        || bytes[0] != kSelfBootSentinel) {
        return std::unexpected(U14Error::BadImage);
    }
    const auto footer = footerAt(bytes);
    if (!footer || *footer + kSelfBootFooterBytes > bytes.size()
        || !sumMatches(bytes, *footer)) {
        return std::unexpected(U14Error::BadImage);
    }
    return SelfBootImage{bytes};
}

}  // namespace dsp
