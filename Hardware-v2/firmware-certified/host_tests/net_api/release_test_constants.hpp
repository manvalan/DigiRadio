// uses-cert: stamp-file GOLD EF0F-380B-8D11-4DE4
/// @file
/// Values of the release tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/ids.hpp"

namespace api_test {

/// Digest of 64 lowercase hexadecimal digits, and its first and last byte.
constexpr std::string_view kDigestHex =
    "00112233445566778899aabbccddeeff102132435465768798a9babbdcddfeff";
constexpr std::uint8_t kDigestSecondByte = 0x11;
constexpr std::uint8_t kDigestLastByte = 0xFF;

/// The ELF digest the fake image reports, unlike the appended one.
constexpr std::array<std::uint8_t, core::Sha256Tag::kLength> kElfBytes{1, 2,
                                                                     3};

/// Another digest.
constexpr std::string_view kOtherDigestHex =
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff";

/// A digest written in uppercase.
constexpr std::string_view kUpperDigestHex =
    "00112233445566778899AABBCCDDEEFF102132435465768798A9BABBDCDDFEFF";

/// URL of the image of the good manifest.
constexpr std::string_view kImageUrl =
    "https://digiradio.michelebigi.it/firmware/v2/digiradio-v2-1.2.0.bin";

/// Size of the image of the good manifest.
constexpr std::int64_t kImageSize = 1545392;

/// Approved entries that are one too many, and far too many.
constexpr std::size_t kOneApprovedTooMany = 17;
constexpr std::size_t kFarTooManyApproved = 65;

/// Longest name, and one character more.
constexpr std::size_t kLongestReleaseName = 31;
constexpr std::size_t kNameTooLong = 32;

/// Bytes of the buffer a manifest is read into.
constexpr std::size_t kManifestBufferBytes = 4097;

/// The address of the station of the version tests, and its text.
constexpr std::array<std::uint8_t, 4> kStationBytes{192, 168, 1, 20};
constexpr std::string_view kStationText = "192.168.1.20";

}  // namespace api_test
