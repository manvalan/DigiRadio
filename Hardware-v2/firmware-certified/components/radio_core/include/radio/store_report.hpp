// uses-cert: stamp-file GOLD 5A34-285D-112D-C1DD
/// @file
/// State of the image store, as plain values.
#pragma once

#include <array>
#include <cstdint>

#include "radio/image_store_constants.hpp"

namespace radio {

/// What the image store holds.
enum class StoreState : std::uint8_t {
    /// No valid header: missing, erased or damaged.
    Absent,
    /// The header is good and every image has its CRC.
    Valid,
    /// The header is good and at least one image does not have its CRC.
    CrcBad,
};

/// One image as the header describes it, and whether its bytes agree. The
/// legacy layout has no version: size and CRC are the identity of an image.
// uses-cert: stamp GOLD 8B49-C71F-491A-6A23
struct ImageReport {
    /// Bytes of the image.
    std::uint32_t size = 0;
    /// CRC-32 written in the header.
    std::uint32_t crc32 = 0;
    /// The image was read to its end and has that CRC.
    bool ok = false;
};

/// The store at one instant. With StoreState::Absent the images mean nothing.
// uses-cert: stamp GOLD 4462-68F4-697B-89A2
struct StoreReport {
    /// What the store holds.
    StoreState state = StoreState::Absent;
    /// The images, in the order of BlobId.
    std::array<ImageReport, kStoreBlobCount> images{};
};

}  // namespace radio
