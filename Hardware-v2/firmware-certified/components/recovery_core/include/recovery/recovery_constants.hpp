// uses-cert: stamp-file GOLD 8F84-378F-615C-BAB8
/// @file
/// Every value of the installer of the recovery image.
#pragma once

#include <cstddef>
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
