// uses-cert: stamp-file GOLD 5A76-E480-824B-D837
/// @file
/// Table of contents of the image store, in the legacy BlobStore layout:
/// magic "DRSI4684", format version, one entry (offset, size, CRC-32) per
/// image and the CRC-32 of the bytes before it. Words are little-endian.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "core/ids.hpp"
#include "radio/image_store_constants.hpp"
#include "radio/radio_error.hpp"
#include "radio/store_types.hpp"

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
// uses-cert: stamp GOLD A57B-681D-CFF4-D53D
struct BlobEntry {
    /// Bytes from the start of the store.
    StoreOffset offset{core::Size<core::bytes>{0}};
    /// Bytes of the image.
    core::Size<core::bytes> size{0};
    /// CRC-32 of the image.
    core::Crc32 crc32{0};
};

/// A store header that was read and found valid.
// uses-cert: stamp GOLD A241-A44E-1489-3462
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
