// uses-cert: stamp-file GOLD 4D1E-4DB4-7582-A1BA
/// @file
/// State of the image store, as plain values.
#pragma once

#include <array>
#include <cstdint>

#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "radio/image_store_constants.hpp"

namespace radio {

/// Whether an image of the store can be loaded.
enum class ImageVerdict : std::uint8_t {
    /// Its bytes do not match the header.
    Bad,
    /// Its bytes match.
    Good,
};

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
// uses-cert: stamp GOLD 0BD9-832D-EF21-5165
struct ImageReport {
    /// Bytes of the image.
    core::Size<core::bytes> size{0};
    /// CRC-32 written in the header.
    core::Crc32 crc32{0};
    /// The image is a whole number of words, was read to its end and has
    /// that CRC.
    ImageVerdict verdict = ImageVerdict::Bad;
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
