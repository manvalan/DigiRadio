// uses-cert: stamp-file GOLD 6C9D-ED0A-3B6F-EED2
/// @file
/// Marker that identifies a safe image and the bounds of its search.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "boot/partition_constants.hpp"

namespace boot {

/// The text "DigiRadio-SAFE-%02X%02X" XOR-encoded with kSafeMarkerXorKey.
/// The encoding keeps this production image from containing the marker, so
/// only images that really are safe match it.
constexpr std::array<std::uint8_t, 23> kSafeMarkerXor = {
    0x1E, 0x33, 0x3D, 0x33, 0x08, 0x3B, 0x3E, 0x33, 0x35, 0x77, 0x09, 0x1B,
    0x1C, 0x1F, 0x77, 0x7F, 0x6A, 0x68, 0x02, 0x7F, 0x6A, 0x68, 0x02};

/// Key used to XOR-encode the safe marker.
constexpr std::uint8_t kSafeMarkerXorKey = 0x5A;

/// Length of the decoded safe marker in bytes.
constexpr std::size_t kSafeMarkerLength = kSafeMarkerXor.size();

/// Bytes kept between two blocks so a marker split across them is found.
constexpr std::size_t kSafeMarkerTailLength = kSafeMarkerLength - 1;

/// The whole OTA slot is searched: a marker missed anywhere in it would make
/// a safe slot look like a production one, which may be written.
constexpr std::size_t kScanLimitBytes =
    static_cast<std::size_t>(kOtaSlotCapacityBytes.value());

/// Size of the blocks in which the image partition is read.
constexpr std::size_t kScanChunkBytes = 4096;

}  // namespace boot
