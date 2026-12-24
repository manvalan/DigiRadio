// uses-cert: stamp-file GOLD E463-739E-21FD-10B3
/// @file
/// Every value of the installer of the recovery image.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "boot/partition_constants.hpp"
#include "core/quantity.hpp"

namespace recovery {

/// The only site a recovery image is read from, as the update page names it
/// (net_shell/www/src/config.js, siteBase).
constexpr std::string_view kSiteBase = "https://digiradio.michelebigi.it";

/// Folder of the releases of this board (config.js, firmwarePath).
constexpr std::string_view kFirmwarePath = "/firmware/v2/";

/// Characters a file name of the folder may hold, besides '/'.
constexpr std::string_view kFileCharacters =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._+~/";

/// Path segment that would climb out of the folder.
constexpr std::string_view kParentSegment = "..";

/// Longest address accepted.
constexpr std::size_t kImageUrlMaxBytes = 256;

/// The hexadecimal digits of a digest, in the order of their values.
constexpr std::string_view kHexDigits = "0123456789abcdef";

/// Hexadecimal digits of one byte.
constexpr std::size_t kDigitsPerByte = 2;

/// Range of the length of an image: one byte to the whole OTA slot.
// uses-cert: stamp GOLD 1831-045E-437F-17BE
struct ImageSizeRange {
    static constexpr core::Size<core::bytes> kMin{1};
    static constexpr core::Size<core::bytes> kMax = boot::kOtaSlotCapacityBytes;
};

}  // namespace recovery

namespace recovery {

/// Tries allowed to install one digest.
constexpr std::uint8_t kInstallAttemptsMax = 3;

/// Range of the tries already spent on a digest.
// uses-cert: stamp GOLD 37BF-9CD9-7B3F-5D0C
struct InstallAttemptsRange {
    static constexpr std::uint8_t kMin = 0;
    static constexpr std::uint8_t kMax = kInstallAttemptsMax;
};

}  // namespace recovery

namespace recovery {

/// First byte of an ESP-IDF application image (esp_image_header_t).
constexpr std::byte kImageMagic{0xE9};

/// Where the app descriptor starts: after the image header and the header of
/// the first segment. A slot without its magic there reads as empty.
constexpr std::size_t kAppDescriptorOffset = 32;

/// Magic of the app descriptor, 0xABCD5432, as it lies in flash.
constexpr std::array<std::byte, 4> kAppDescriptorMagic = {
    std::byte{0x32}, std::byte{0x54}, std::byte{0xCD}, std::byte{0xAB}};

}  // namespace recovery
