// uses-cert: stamp-file GOLD 5C71-45AE-43DC-A14B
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

/// An image that passes every check.
// uses-cert: stamp GOLD C07E-905E-4AEA-EA09
inline Bytes recoveryImage()
{
    Bytes image(kImageLength, kBodyFill);
    image.front() = kImageMagicByte;
    std::ranges::copy(kDescriptorBytes, image.begin() + kDescriptorAt);
    putMarker(image, kMarkerAt);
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

/// The approved entry of a manifest that offers these bytes.
// uses-cert: stamp GOLD 8188-B955-FF47-90C9
inline recovery::RecoveryEntry entryOf(const Bytes& image)
{
    const std::string hex = hexOf(fakeDigest(image));
    const std::array<std::string_view, 1> approved = {hex};
    const core::Size<core::bytes> size{
        static_cast<core::bytes::Rep>(image.size())};
    return recovery::RecoveryEntry::fromFields({kUrl, size, hex, approved})
        .value();
}

}  // namespace recovery_test
