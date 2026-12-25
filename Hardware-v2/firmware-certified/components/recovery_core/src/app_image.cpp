// uses-cert: stamp-file GOLD C50B-09A7-B51E-4965
/// @file
/// Walking the segments of an application image to its appended digest.

#include "recovery/app_image.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "core/little_endian.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

/// Where the segment that starts at this place ends, if it is all there.
// uses-cert: stamp GOLD 4BA7-DF25-2C89-FE95
std::optional<std::size_t> segmentEnd(std::span<const std::byte> image,
                                      std::size_t at)
{
    if (image.size() - at < kSegmentHeaderBytes) {
        return std::nullopt;
    }
    const std::span<const std::uint8_t> raw{
        reinterpret_cast<const std::uint8_t*>(image.data()), image.size()};
    const std::size_t length = core::readU32Le(raw, at + kSegmentLengthAt);
    const std::size_t data = at + kSegmentHeaderBytes;
    if (length > image.size() - data) {
        return std::nullopt;
    }
    return data + length;
}

/// Where the last segment ends, if the header counts them right.
// uses-cert: stamp GOLD C5B6-74D0-99E8-9AB1
std::optional<std::size_t> segmentsEnd(std::span<const std::byte> image)
{
    const auto count =
        std::to_integer<std::size_t>(image[kSegmentCountAt]);
    if (count == 0 || count > kMaxSegments) {
        return std::nullopt;
    }
    std::optional<std::size_t> at = kImageHeaderBytes;
    for (std::size_t made = 0; at && made < count; ++made) {
        at = segmentEnd(image, *at);
    }
    return at;
}

/// Where the appended digest starts, if it ends the bytes.
// uses-cert: stamp GOLD C87E-5505-15FB-0DE9
std::optional<std::size_t> digestStart(std::span<const std::byte> image)
{
    if (image.size() < kImageHeaderBytes ||
        image[kHashAppendedAt] != kHashAppended) {
        return std::nullopt;
    }
    const auto end = segmentsEnd(image);
    if (!end) {
        return std::nullopt;
    }
    const std::size_t at = *end + kChecksumAlign - (*end % kChecksumAlign);
    if (at + core::Sha256Tag::kLength != image.size()) {
        return std::nullopt;
    }
    return at;
}

}  // namespace

// uses-cert: stamp GOLD 2F3D-E41E-E27D-17D9
std::optional<AppendedDigest> appendedDigestOf(
    std::span<const std::byte> image)
{
    const auto at = digestStart(image);
    if (!at) {
        return std::nullopt;
    }
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    std::ranges::transform(image.subspan(*at), raw.begin(),
                           std::to_integer<std::uint8_t>);
    return AppendedDigest{core::Sha256Digest{raw}, *at};
}

}  // namespace recovery
