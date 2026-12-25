// uses-cert: stamp-file GOLD BC3E-F1E5-87B2-DE45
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
// uses-cert: stamp GOLD B0AF-8404-5B73-1A6E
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
// uses-cert: stamp GOLD 3312-0C40-2CD0-A343
class FakeSha256 final : public recovery::ISha256 {
public:
    /// The fake digest of the bytes.
    // uses-cert: stamp GOLD 6D49-8607-BD2D-165A
    std::optional<core::Sha256Digest> of(
        std::span<const std::byte> data) const override
    {
        return fakeDigest(data);
    }
};

/// Writes the marker of a recovery image at this place.
// uses-cert: stamp GOLD EA3D-03FB-3D54-8946
inline void putMarker(Bytes& image, std::size_t at)
{
    for (const std::uint8_t coded : boot::kSafeMarkerXor) {
        image[at++] = static_cast<std::byte>(coded ^ boot::kSafeMarkerXorKey);
    }
}

/// The digest of an image without the one appended to it.
// uses-cert: stamp GOLD 4DBA-3ABB-0BB4-F565
inline core::Sha256Digest contentDigest(std::span<const std::byte> image)
{
    const std::size_t covered =
        image.size() > kDigestLength ? image.size() - kDigestLength
                                     : image.size();
    return fakeDigest(image.first(covered));
}

/// The last bytes of an image, where its digest is appended.
// uses-cert: stamp GOLD DCE3-3BC5-7031-E327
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
// uses-cert: stamp GOLD 09B5-E266-A769-3966
inline void seal(Bytes& image)
{
    std::size_t at = image.size() - kDigestLength;
    const core::Sha256Digest digest = contentDigest(image);
    for (const std::uint8_t byte : digest.bytes()) {
        image[at++] = static_cast<std::byte>(byte);
    }
}

/// One segment that ends one byte, the checksum, before the digest.
// uses-cert: stamp GOLD 46C5-0113-83D9-AC35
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
// uses-cert: stamp GOLD C0F0-CCAB-5C80-BC12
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
// uses-cert: stamp GOLD 8619-B977-8C30-5598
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
// uses-cert: stamp GOLD 0B89-3645-C879-2024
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
// uses-cert: stamp GOLD B23D-C755-CE19-6657
inline recovery::RecoveryEntry entryOf(const Bytes& image)
{
    return entryApproving(image, contentDigest(image));
}

}  // namespace recovery_test
