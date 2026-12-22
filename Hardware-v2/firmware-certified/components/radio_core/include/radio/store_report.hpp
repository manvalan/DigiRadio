// uses-cert: stamp-file GOLD A219-BAA7-CA40-6969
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
    /// The header is good and at least one image cannot be loaded: it does
    /// not have its CRC or is not a whole number of words.
    CrcBad,
};

/// One image as the header describes it, and whether it can be loaded. The
/// legacy layout has no version: size and CRC are the identity of an image.
// uses-cert: stamp GOLD 740C-EE93-2EED-7F0B
struct ImageReport {
    /// Bytes of the image.
    std::uint32_t size = 0;
    /// CRC-32 written in the header.
    std::uint32_t crc32 = 0;
    /// The image is a whole number of words, was read to its end and has
    /// that CRC.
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
