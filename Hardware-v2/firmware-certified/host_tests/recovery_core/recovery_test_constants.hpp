// uses-cert: stamp-file GOLD D554-3CFE-45D2-0EDE
/// @file
/// Values of the host tests of recovery_core.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"

namespace recovery_test {

/// A recovery image on the site.
constexpr std::string_view kUrl =
    "https://digiradio.michelebigi.it/firmware/v2/recovery.bin";

/// Addresses no entry may be built from.
constexpr std::array<std::string_view, 8> kRefusedUrls = {
    "http://digiradio.michelebigi.it/firmware/v2/recovery.bin",
    "https://example.org/firmware/v2/recovery.bin",
    "https://digiradio.michelebigi.it.example.org/firmware/v2/a.bin",
    "https://user@digiradio.michelebigi.it/firmware/v2/a.bin",
    "https://digiradio.michelebigi.it/firmware/v1/a.bin",
    "https://digiradio.michelebigi.it/firmware/v2/",
    "https://digiradio.michelebigi.it/firmware/v2/../a.bin",
    "https://digiradio.michelebigi.it/firmware/v2/a.bin?x=y"};

/// Digest of the offered image.
constexpr std::string_view kDigestHex =
    "00ff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab";

/// Digest of another image.
constexpr std::string_view kOtherDigestHex =
    "ffff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab";

/// First and second byte of kDigestHex.
constexpr std::uint8_t kFirstDigestByte = 0x00;
constexpr std::uint8_t kSecondDigestByte = 0xFF;

/// Texts that are no digest: short, long, upper case, not hexadecimal.
constexpr std::array<std::string_view, 4> kRefusedDigests = {
    "00ff",
    "00ff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab00",
    "00FF0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab",
    "0gff0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab"};

/// A length an image may have.
constexpr core::Size<core::bytes> kImageBytes{0x30000};

/// The whole slot, the largest image.
constexpr core::Size<core::bytes> kSlotBytes{0x400000};

/// One byte more than the slot.
constexpr core::Size<core::bytes> kTooManyBytes{0x400001};

/// No byte at all.
constexpr core::Size<core::bytes> kNoBytes{0};

}  // namespace recovery_test

namespace recovery_test {

/// Tries of a record that has not used them all.
constexpr std::uint8_t kOneAttempt = 1;

/// Every try allowed for one digest.
constexpr std::uint8_t kAllAttempts = 3;

}  // namespace recovery_test
