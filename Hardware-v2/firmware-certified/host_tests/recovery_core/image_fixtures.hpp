// uses-cert: stamp-file GOLD 84FB-0CE4-7F0B-C124
/// @file
/// A recovery image built in memory, a fake SHA-256 and its entry.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "boot/safe_marker_constants.hpp"
#include "recovery/recovery_entry.hpp"
#include "recovery/sha256.hpp"
#include "recovery_test_constants.hpp"

namespace recovery_test {

using Bytes = std::vector<std::byte>;

/// A digest that changes with any byte; it is not SHA-256.
// uses-cert: stamp GOLD 9984-3147-A9D8-C054
inline core::Sha256Digest fakeDigest(std::span<const std::byte> data)
{
    std::uint64_t hash = kFnvBasis;
    for (const std::byte byte : data) {
        hash = (hash ^ std::to_integer<std::uint64_t>(byte)) * kFnvPrime;
    }
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    for (std::size_t index = 0; index < raw.size(); ++index) {
        const std::size_t shift = (index % kByteBits) * kByteBits;
        raw[index] = static_cast<std::uint8_t>(hash >> shift);
    }
    return core::Sha256Digest{raw};
}

/// The port over fakeDigest().
// uses-cert: stamp GOLD A8B8-4DF7-C981-DD9F
class FakeSha256 final : public recovery::ISha256 {
public:
    /// The fake digest of the bytes.
    // uses-cert: stamp GOLD 5E38-7B79-5B79-9E8F
    std::optional<core::Sha256Digest> of(
        std::span<const std::byte> data) const override
    {
        return fakeDigest(data);
    }
};

/// Writes the marker of a recovery image at this place.
// uses-cert: stamp GOLD 523A-1A26-1574-92D5
inline void putMarker(Bytes& image, std::size_t at)
{
    for (const std::uint8_t coded : boot::kSafeMarkerXor) {
        image[at++] = static_cast<std::byte>(coded ^ boot::kSafeMarkerXorKey);
    }
}

/// The digest of an image without the one appended to it.
// uses-cert: stamp GOLD D9AD-0319-5DA7-D40E
inline core::Sha256Digest contentDigest(std::span<const std::byte> image)
{
    const std::size_t covered =
        image.size() > kDigestLength ? image.size() - kDigestLength
                                     : image.size();
    return fakeDigest(image.first(covered));
}

/// The last bytes of an image, where its digest is appended.
// uses-cert: stamp GOLD D5EF-7B52-ABCE-5C2E
inline core::Sha256Digest trailingBytes(const Bytes& image)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    std::size_t at = image.size() - raw.size();
    for (std::uint8_t& byte : raw) {
        byte = std::to_integer<std::uint8_t>(image[at++]);
    }
    return core::Sha256Digest{raw};
}

/// Appends again the digest of an image that was changed.
// uses-cert: stamp GOLD 52AD-EE9F-7D05-3073
inline void seal(Bytes& image)
{
    std::size_t at = image.size() - kDigestLength;
    for (const std::uint8_t byte : contentDigest(image).bytes()) {
        image[at++] = static_cast<std::byte>(byte);
    }
}

/// One segment that ends one byte, the checksum, before the digest.
// uses-cert: stamp GOLD FED2-A1DA-D63D-9874
inline void layOut(Bytes& image)
{
    image[kSegmentCountAt] = kOneSegment;
    image[kHashAppendedAt] = kHashAppended;
    std::size_t length =
        image.size() - kDigestLength - 1 - kSegmentDataAt;
    for (std::size_t index = 0; index <= kHighByte; ++index) {
        image[kSegmentLengthAt + index] = static_cast<std::byte>(length);
        length >>= kByteBits;
    }
}

/// An image that passes every check.
// uses-cert: stamp GOLD BB6E-C5C7-B463-DEA5
inline Bytes recoveryImage()
{
    Bytes image(kImageLength, kBodyFill);
    image.front() = kImageMagicByte;
    std::ranges::copy(kDescriptorBytes, image.begin() + kDescriptorAt);
    putMarker(image, kMarkerAt);
    layOut(image);
    seal(image);
    return image;
}

/// The digest in the text of a manifest.
// uses-cert: stamp GOLD 92E0-3961-68F5-5C31
inline std::string hexOf(const core::Sha256Digest& digest)
{
    std::string text;
    for (const std::uint8_t byte : digest.bytes()) {
        text += recovery::kHexDigits[byte / recovery::kHexDigits.size()];
        text += recovery::kHexDigits[byte % recovery::kHexDigits.size()];
    }
    return text;
}

/// The entry of a manifest that offers these bytes and approves one digest.
// uses-cert: stamp GOLD 4099-7F8E-CA91-3C54
inline recovery::RecoveryEntry entryApproving(
    const Bytes& image, const core::Sha256Digest& approvedDigest)
{
    const std::string file = hexOf(fakeDigest(image));
    const std::string listed = hexOf(approvedDigest);
    const std::array<std::string_view, 1> approved = {listed};
    const core::Size<core::bytes> size{
        static_cast<core::bytes::Rep>(image.size())};
    return recovery::RecoveryEntry::fromFields(
               {kVersion, kUrl, size, file, approved})
        .value();
}

/// The approved entry of a manifest that offers these bytes.
// uses-cert: stamp GOLD 5A85-736A-6D5B-95F7
inline recovery::RecoveryEntry entryOf(const Bytes& image)
{
    return entryApproving(image, contentDigest(image));
}

}  // namespace recovery_test
