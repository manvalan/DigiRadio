// uses-cert: stamp-file GOLD FA7C-E751-B58A-19A0
/// @file
/// Table of contents of the image store, in the legacy BlobStore layout:
/// magic "DRSI4684", format version, one entry (offset, size, CRC-32) per
/// image and the CRC-32 of the bytes before it. Words are little-endian.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/image_store_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Images kept in the store, in the order of their entries.
enum class BlobId : std::uint8_t {
    /// Patch of the ROM of the chip.
    RomPatch,
    /// DAB application image.
    DabImage,
    /// FM application image.
    FmImage,
};

/// Where one image lives inside the store.
// uses-cert: stamp GOLD CA4E-7591-83CE-06FC
struct BlobEntry {
    /// Bytes from the start of the store.
    std::uint32_t offset;
    /// Bytes of the image.
    std::uint32_t size;
    /// CRC-32 of the image.
    std::uint32_t crc32;
};

/// A store header that was read and found valid.
// uses-cert: stamp GOLD 1B26-7D5F-511B-AD72
class StoreHeader {
public:
    /// Place of one image.
    [[nodiscard]] BlobEntry entry(BlobId id) const noexcept;

private:
    using Entries = std::array<BlobEntry, kStoreBlobCount>;

    explicit StoreHeader(const Entries& entries) noexcept;

    friend RadioResult<StoreHeader> parseStoreHeader(
        std::span<const std::uint8_t> bytes) noexcept;

    Entries entries_;
};

/// Reads the first bytes of the store. ImageMissing when there is no valid
/// header there, erased flash included: the store then holds no image.
/// ImageCorrupt is left to the check of an image against its CRC.
[[nodiscard]] RadioResult<StoreHeader> parseStoreHeader(
    std::span<const std::uint8_t> bytes) noexcept;

}  // namespace radio
