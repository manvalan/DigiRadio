// uses-cert: stamp-file GOLD BFC6-744D-BCA4-38B3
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

/// What a version starts with.
constexpr std::string_view kVersionPrefix = "v";

/// What comes before the suffix of a version.
constexpr char kSuffixSeparator = '-';

/// Characters of the suffix of a version.
constexpr std::string_view kSuffixCharacters =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.";

/// The hexadecimal digits of a digest, in the order of their values.
constexpr std::string_view kHexDigits = "0123456789abcdef";

/// Hexadecimal digits of one byte.
constexpr std::size_t kDigitsPerByte = 2;

/// Range of the length of an image: one byte to the whole OTA slot.
// uses-cert: stamp GOLD F416-3EE4-0511-AC83
struct ImageSizeRange {
    /// Shortest and longest image.
    static constexpr core::Size<core::bytes> kMin{1};
    /// The whole slot.
    static constexpr core::Size<core::bytes> kMax = boot::kOtaSlotCapacityBytes;
};

}  // namespace recovery

namespace recovery {

/// Tries allowed to install one digest while the slot holds its old image.
constexpr std::uint8_t kInstallAttemptsMax = 3;

/// Range of the tries counted on a digest; a touched slot goes on being
/// tried with the count at its end.
// uses-cert: stamp GOLD B394-97B7-C498-6461
struct InstallAttemptsRange {
    /// None spent yet.
    static constexpr std::uint8_t kMin = 0;
    /// All spent.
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

namespace recovery {

/// Bytes of a flash sector; the first one of the slot is written last.
constexpr core::Size<core::bytes> kSectorBytes{4096};

/// Bytes erased, or written, in one move, so the caller can give a heartbeat
/// between two of them: a 64 KB block of the flash.
constexpr core::Size<core::bytes> kEraseChunkBytes{0x10000};

}  // namespace recovery

namespace recovery {

/// Bytes of the header of an image (esp_image_header_t).
constexpr std::size_t kImageHeaderBytes = 24;

/// Where the header counts the segments, and how many it may count.
constexpr std::size_t kSegmentCountAt = 1;
constexpr std::size_t kMaxSegments = 16;

/// Where the header says whether a digest is appended, and how it says yes.
constexpr std::size_t kHashAppendedAt = 23;
constexpr std::byte kHashAppended{1};

/// Bytes of the header of a segment, and where it says its length.
constexpr std::size_t kSegmentHeaderBytes = 8;
constexpr std::size_t kSegmentLengthAt = 4;

/// The appended digest starts at the next multiple of this after the
/// segments, which leaves room for the checksum byte.
constexpr std::size_t kChecksumAlign = 16;

}  // namespace recovery

namespace recovery {

/// The wait after a download that failed or gave a wrong image: 30 minutes.
constexpr core::Delay<core::ms> kFetchRetry{30 * 60 * 1000};

/// The wait after a write that left the slot touched: 30 minutes.
constexpr core::Delay<core::ms> kTouchedRetry{30 * 60 * 1000};

/// The longest an installation may take, from the last conditions before the
/// download to the read back; a restore of the old image has as long again.
/// The long worker is taken all that time. At worst: 3 min of download
/// (its own limit), about 2 min to erase and 1 min to write 4 MB with a slow
/// flash, under 1 min to copy the old image and read the slot back twice;
/// 15 minutes is more than twice that.
constexpr core::Delay<core::ms> kInstallDeadline{15 * 60 * 1000};

}  // namespace recovery
